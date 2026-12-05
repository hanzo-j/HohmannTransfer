#pragma once

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

namespace analysis {
    class CSVExporter {
    
        private:
            std::ofstream file;

            void writeField(std::string_view value) {
                if (value.find_first_of(",\"\r\n") == std::string_view::npos) {
                    file << value;
                    
                    return;
                }

                file << '"';

                for (char c : value) {
                    if (c == '"') {
                        file << '"';
                    }

                    file << c;
                }

                file << '"';
            }

            template <typename T> requires std::is_arithmetic_v<T>

            void writeField(T value) {
                file << value;
            }

            template <typename T>
            void writeField(const std::optional<T>& value) {
                if (value.has_value()) {
                    writeField(*value);
                }
            }

        public:
            explicit CSVExporter(
                const std::filesystem::path& path
            ) {
                if (path.has_parent_path()) {
                    std::filesystem::create_directories(
                        path.parent_path()
                    );
                }

                file.open(
                    path,
                    std::ios::out | std::ios::trunc
                );

                if (!file.is_open()) {
                    throw std::runtime_error("Cannot open CSV file: " + path.string());
                }

                file.imbue(std::locale::classic());

                file << std::setprecision(
                    std::numeric_limits<double>::max_digits10
                );

                file.exceptions(
                    std::ios::failbit | std::ios::badbit
                );
            }

            template <typename... Fields>
            void writeRow(const Fields&... fields) {
                static_assert(
                    sizeof...(Fields) > 0,
                    "A CSV row must contain at least one field"
                );

                bool first = true;

                auto append = [&](const auto& value) {
                    if (!first) {
                        file << ',';
                    }

                    writeField(value);

                    first = false;
                };

                (append(fields), ...);

                file << '\n';
            }

            void close() {
                file.close();
            }
    };
}