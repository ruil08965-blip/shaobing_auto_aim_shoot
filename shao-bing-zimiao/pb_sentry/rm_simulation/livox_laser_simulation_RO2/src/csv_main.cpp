//
// Created by lfc on 2021/3/1.
//
#include "ros2_livox/csv_reader.hpp"

int main(int argc, char const* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: read_scan_csv /path/to/scan.csv\n";
        return 2;
    }
    std::vector<std::vector<double>> datas;
    return CsvReader::ReadCsvFile(argv[1], datas) ? 0 : 1;
}
