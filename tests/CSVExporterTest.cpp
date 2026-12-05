#include <iostream>
#include <optional>

#include "analysis/CSVExporter.hpp"

int main() {
    analysis::CSVExporter csv(
        "data/exporter_test.csv"
    );

    csv.writeRow(
        "mission",
        "time_step_s",
        "error_km",
        "period_days",
        "note"
    );

    csv.writeRow(
        "Earth -> Mars",
        3600,
        7.112083858e-6,
        std::optional<double>{517.8303},
        "Nominal"
    );

    csv.writeRow(
        "Test, trajectory",
        7200,
        1.2345678901234567,
        std::optional<double>{},
        "Contains \"quotes\""
    );

    csv.close();

    std::cout << "CSV export complete.\n";

    return 0;
}