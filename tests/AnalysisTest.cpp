#include "TestSupport.hpp"
#include "analysis/CSVExporter.hpp"
#include "analysis/Experiment.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <locale>

using test::check;
using test::checkNear;
namespace fs=std::filesystem;

namespace {
    // CTest uses its own build-directory working folder.
    struct Scratch {
        fs::path directory="regression_csv_scratch";
        Scratch() { check(fs::create_directory(directory),"Scratch directory already exists"); }
        ~Scratch() { std::error_code ec; fs::remove_all(directory,ec); }
    };
    std::string readText(const fs::path& path) {
        std::ifstream in(path); // Text mode handles Windows CRLF.
        check(in.is_open(),"Read exported file");
        return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
    }
    struct CommaDecimal : std::numpunct<char> {
        char do_decimal_point() const override {return ',';}
    };
    struct LocaleGuard {
        std::locale old=std::locale();
        ~LocaleGuard(){std::locale::global(old);}
    };
}

int main() {
    test::Suite suite;
    suite.run("CSV quoting, newlines and optional fields", [] {
        Scratch scratch;
        const auto path=scratch.directory/"nested"/"output.csv";
        analysis::CSVExporter csv(path);
        csv.writeRow("name","note","value","optional");
        csv.writeRow("Earth,Mars","He said \"hi\"",42,std::optional<double>{});
        csv.writeRow("line\nbreak","plain",-3,std::optional<double>{1.25});
        csv.close();
        check(readText(path)=="name,note,value,optional\n\"Earth,Mars\",\"He said \"\"hi\"\"\",42,\n\"line\nbreak\",plain,-3,1.25\n","Exact CSV contents");
    });
    suite.run("CSV double round-trip and locale independence", [] {
        Scratch scratch;
        LocaleGuard guard;
        std::locale::global(std::locale(std::locale::classic(),new CommaDecimal));
        const auto path=scratch.directory/"precision.csv";
        const double value=1.2345678901234567;
        analysis::CSVExporter csv(path);
        csv.writeRow(value,1.25);
        csv.close();
        const auto line=readText(path);
        std::istringstream parsed(line);
        parsed.imbue(std::locale::classic());
        double actual=0, second=0; char delimiter=0;
        check(static_cast<bool>(parsed>>actual>>delimiter>>second),"Parse numeric row");
        check(delimiter==',',"CSV field delimiter");
        checkNear(actual,value,0,"Exact double round-trip");
        checkNear(second,1.25,0,"Classic decimal separator");
    });
    suite.run("CSV overwrites prior contents", [] {
        Scratch scratch;
        const auto path=scratch.directory/"replace.csv";
        {analysis::CSVExporter csv(path);csv.writeRow("first",123);csv.close();}
        {analysis::CSVExporter csv(path);csv.writeRow("second");csv.close();}
        check(readText(path)=="second\n","Truncated previous file");
    });
    suite.run("Experiment results and step count", [] {
        using namespace simulation;
        SimulationConfig c;
        c.termination.mode=TerminationMode::FixedDuration;
        c.termination.fixedDuration=2*c.timeStep+123;
        const auto result=analysis::runExperiment(c,3);
        check(result.stepCount==3,"Full and partial step count");
        check(result.terminationReason==TerminationReason::FixedDurationReached,"Termination reason");
        checkNear(result.metrics.elapsedTime,c.termination.fixedDuration,0,"Elapsed time");
        checkNear(result.config.timeStep,c.timeStep,0,"Returned configuration");
        checkNear(result.solution.r1,c.r1,0,"Returned solution");
        checkNear(result.metrics.distanceToTarget,(result.finalSpacecraft.position-result.finalTarget.position).norm(),1e-5,"Returned separation");
        checkNear(result.metrics.relativeVelocity,(result.finalSpacecraft.velocity-result.finalTarget.velocity).norm(),1e-10,"Returned relative speed");
        checkNear(result.orbitalElements.specificEnergy,physics::specificEnergy(result.finalSpacecraft,c.mu),1e-6,"Returned energy");
    });
    suite.run("Experiment execution guards", [] {
        simulation::SimulationConfig c;
        test::checkThrows<std::invalid_argument>([&]{analysis::runExperiment(c,0);},"Zero step limit");
        test::checkThrows<std::runtime_error>([&]{analysis::runExperiment(c,1);},"Exceeded step limit");
        c.termination.mode=simulation::TerminationMode::FreePropagation;
        test::checkThrows<std::invalid_argument>([&]{analysis::runExperiment(c);},"Unbounded experiment");
    });
    return suite.finish();
}
