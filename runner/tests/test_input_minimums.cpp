#include "nutmeg/runner/cli.h"
#include "nutmeg/runner/match_input.h"

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

using namespace nutmeg::runner;
using json = nlohmann::json;
namespace fs = std::filesystem;

namespace {

json validFixture()
{
    std::ifstream in(fs::path(NUTMEG_RUNNER_DIR) / "tests" / "data" / "valid_match.json", std::ios::binary);
    REQUIRE(in.good());
    return json::parse(std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()));
}

std::vector<std::string> problemPaths(const json& doc)
{
    MatchInput input;
    std::vector<std::string> paths;
    for (const auto& problem : parseMatchInput(doc, input)) {
        paths.push_back(problem.path);
    }
    return paths;
}

bool reported(const std::vector<std::string>& paths, const std::string& path)
{
    return std::find(paths.begin(), paths.end(), path) != paths.end();
}

}

TEST_CASE("a zero id, shirt or attribute is below the schema minimum of 1")
{
    json doc = validFixture();
    doc["home"]["lineup"][1]["id"] = 0u;
    doc["home"]["lineup"][2]["shirt"] = 0u;
    doc["away"]["lineup"][3]["attributes"]["pace"] = 0u;

    const auto paths = problemPaths(doc);

    CHECK(reported(paths, "/home/lineup/1/id"));
    CHECK(reported(paths, "/home/lineup/2/shirt"));
    CHECK(reported(paths, "/away/lineup/3/attributes/pace"));
}

TEST_CASE("schema version 0 is refused as an unsupported version")
{
    json doc = validFixture();
    doc["schemaVersion"] = 0u;

    CHECK(checkVersions(doc).size() == 1);
    CHECK(reported(problemPaths(doc), "/schemaVersion"));

    const fs::path file = fs::temp_directory_path() / "nutmeg_runner_test_schema_zero.json";
    std::ofstream(file) << doc.dump();
    std::ostringstream out;
    std::ostringstream err;
    const int code = runCli({file.string()}, out, err);
    fs::remove(file);

    CHECK(code == kExitUnsupportedVersion);
}

TEST_CASE("fields whose minimum is 0 still accept 0")
{
    json doc = validFixture();
    doc["seed"] = 0u;
    doc["home"]["lineup"][0]["slot"] = 0u;

    CHECK(problemPaths(doc).empty());
}
