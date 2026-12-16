#include <eagler/io/OutputPath.hpp>
#ifdef _WIN32
#include <eagler/io/WindowsFilePath.hpp>
#endif

#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>

int main()
{
    namespace fs = std::filesystem;
    using eagler::io::OutputAliasesInput;
    const auto parent = fs::canonical(fs::temp_directory_path());
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = parent / ("eagler-output-path-" + std::to_string(stamp));
    assert(fs::create_directory(directory));

    const auto input = directory / fs::u8path(u8"\u539f\u59cb \u5f55\u50cf.rpy");
    const auto output = directory / "report.csv";
    {
        std::ofstream file(input);
        file << "replay input";
    }
    assert(!OutputAliasesInput({}, {input}));
    assert(!OutputAliasesInput(output, {{}, input}));
    assert(OutputAliasesInput(input, {input}));
    assert(OutputAliasesInput(output, {output}));
    assert(OutputAliasesInput(input, {fs::absolute(input)}));

    assert(fs::create_directory(directory / "nested"));
    assert(OutputAliasesInput(directory / "nested" / ".." / input.filename(), {input}));
    const auto hard_link = directory / "hard-link.rpy";
    fs::create_hard_link(input, hard_link);
    assert(eagler::io::EquivalentFiles(input, hard_link));
    bool rejected = false;
    try {
        eagler::io::EquivalentFiles(output, directory / "missing");
    } catch (const fs::filesystem_error& failure) {
        rejected = failure.path1() == output && failure.code();
    }
    assert(rejected);
    assert(OutputAliasesInput(hard_link, {input}));
    assert(OutputAliasesInput(input, {{}, hard_link}));

#ifdef _WIN32
    using eagler::io::WindowsFilePath;
    const std::wstring segment(90, L'\u957f');
    const auto deep = directory / segment / segment / segment;
    const auto extended = WindowsFilePath(deep);
    assert(extended.native().find(L"\\\\?\\") == 0);
    assert(WindowsFilePath(extended) == extended);
    const auto unc = fs::path(L"\\\\server\\share") / segment / segment / segment;
    assert(WindowsFilePath(unc).native() == L"\\\\?\\UNC\\" + unc.native().substr(2));
    assert(fs::create_directories(extended));
    fs::create_hard_link(input, extended / "alias.rpy");
    assert(OutputAliasesInput(deep / "alias.rpy", {input}));
    assert(OutputAliasesInput(input, {deep / "." / "alias.rpy"}));
    assert(!OutputAliasesInput(deep / "output.csv", {input}));
    fs::remove(extended / "alias.rpy");
    fs::remove(extended);
    fs::remove(WindowsFilePath(deep.parent_path()));
    fs::remove(WindowsFilePath(deep.parent_path().parent_path()));
#endif

    // Windows executable suffixes change stat permission bits, not file identity.
    const auto executable_link = directory / "input.exe";
    fs::create_hard_link(input, executable_link);
    assert(OutputAliasesInput(executable_link, {input}));
    assert(OutputAliasesInput(input, {executable_link}));
    const auto separate_copy = directory / "copy.exe";
    fs::copy_file(input, separate_copy);
    assert(!OutputAliasesInput(separate_copy, {input, executable_link}));

    std::error_code error;
    const auto symbolic_link = directory / "symbolic-link.rpy";
    fs::create_symlink(input, symbolic_link, error);
    if (!error) {
        assert(OutputAliasesInput(symbolic_link, {input}));
    } else {
        std::fprintf(stderr, "Symbolic link fixture unavailable: %s\n", error.message().c_str());
    }
    {
        std::ofstream file(output);
        file << "previous report";
    }
    assert(!OutputAliasesInput(output, {input, hard_link}));
    assert(fs::file_size(input) == 12);
    assert(fs::equivalent(directory.parent_path(), parent));
    fs::remove_all(directory);
}
