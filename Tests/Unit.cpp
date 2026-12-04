#include "Check.h"
#include "CSV.h"
#include "Components/AI/SteeringBehavior.h"
#include "Math.h"
#include <sstream>

namespace {

std::optional<std::vector<int>> ReadLevel(const char* csv)
{
    std::istringstream input(csv);
    return CSVHelper::ReadLevel(input, 2, 2);
}

void Normalize()
{
    const auto zero = Vector2::Normalize(Vector2::Zero);
    Check(zero.x == 0.0f && zero.y == 0.0f, "normalizing zero should return zero");
    const auto unit = Vector2::Normalize(Vector2(3.0f, 4.0f));
    Check(Math::NearZero(unit.Length() - 1.0f), "normalizing a nonzero vector should produce unit length");
}

void Steering()
{
    const Vector2 point(5.0f, 8.0f);
    const Vector2 velocity(4.0f, -2.0f);
    const auto seek = SteeringBehavior::Seek(point, point, velocity, 100.0f);
    const auto arrive = SteeringBehavior::Arrive(point, point, velocity, 10.0f, 100.0f);
    Check(seek.x == -velocity.x && seek.y == -velocity.y, "Seek should brake at the target");
    Check(arrive.x == -velocity.x && arrive.y == -velocity.y, "Arrive should brake at the target");
}

void CsvValid()
{
    const std::vector<int> expected{7, -1, 0, 8};
    Check(ReadLevel(" 7 , -1\r\n0,8") == expected, "valid CRLF level without a final newline");
    Check(ReadLevel("7,-1\n0,8\n") == expected, "valid LF level with a final newline");
}

void CsvDimensions()
{
    Check(!ReadLevel("7,-1\n"), "missing row should fail");
    Check(!ReadLevel("7,-1\n0,8\n0,0\n"), "extra row should fail");
    Check(!ReadLevel("7\n0,8"), "short row should fail");
    Check(!ReadLevel("7,-1,0\n0,8"), "long row should fail");
    Check(!ReadLevel("7,-1\n\n0,8"), "blank row should fail");
}

void CsvCells()
{
    for (const char* csv : {"7,-1\n,0", "7,-1\n0,", "7,-1\ntext,0", "7,-1\n8x,0",
                            "7,-1\n9,0", "7,-1\n-2,0", "7,-1\n999999999999,0"})
        Check(!ReadLevel(csv), "invalid tile should fail");
}

void CsvSpawn()
{
    Check(!ReadLevel("0,-1\n0,8"), "level without a player spawn should fail");
    Check(!ReadLevel("7,-1\n7,8"), "level with two player spawns should fail");
}

}

int main(int argc, char** argv)
{
    const TestCase tests[] = {
        {"normalize", Normalize},
        {"steering", Steering},
        {"csv_valid", CsvValid},
        {"csv_dimensions", CsvDimensions},
        {"csv_cells", CsvCells},
        {"csv_spawn", CsvSpawn}
    };
    return RunTest(argc, argv, tests);
}
