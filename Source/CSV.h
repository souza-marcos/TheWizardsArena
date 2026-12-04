#pragma once

#include <charconv>
#include <istream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace CSVHelper
{
    // The arena uses -1 for empty cells and 0 through 8 for tile and actor IDs.
    inline std::optional<std::vector<int>> ReadLevel(std::istream& input, int width, int height)
    {
        if (width <= 0 || height <= 0)
            return std::nullopt;

        std::vector<int> cells;
        int spawnCount = 0;
        std::string line;
        for (int row = 0; row < height; ++row) {
            if (!std::getline(input, line))
                return std::nullopt;

            std::string_view rest(line);
            for (int col = 0; col < width; ++col) {
                const auto comma = rest.find(',');
                if ((comma == std::string_view::npos) != (col == width - 1))
                    return std::nullopt;

                auto cell = rest.substr(0, comma);
                const auto first = cell.find_first_not_of(" \t\r");
                if (first == std::string_view::npos)
                    return std::nullopt;
                cell = cell.substr(first, cell.find_last_not_of(" \t\r") - first + 1);

                int tile = 0;
                const char* end = cell.data() + cell.size();
                const auto result = std::from_chars(cell.data(), end, tile);
                if (result.ec != std::errc{} || result.ptr != end || tile < -1 || tile > 8)
                    return std::nullopt;
                cells.push_back(tile);
                if (tile == 7)
                    ++spawnCount;
                if (comma != std::string_view::npos)
                    rest.remove_prefix(comma + 1);
            }
        }

        if (std::getline(input, line) || input.bad() || spawnCount != 1)
            return std::nullopt;
        return cells;
    }
}
