#include "LasWriter.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace virtual_ground {

namespace {

struct Bounds {
    double min_x{std::numeric_limits<double>::max()};
    double min_y{std::numeric_limits<double>::max()};
    double min_z{std::numeric_limits<double>::max()};
    double max_x{std::numeric_limits<double>::lowest()};
    double max_y{std::numeric_limits<double>::lowest()};
    double max_z{std::numeric_limits<double>::lowest()};
};

Bounds ComputeBounds(const std::vector<GroundPoint>& points) {
    Bounds bounds;
    for (const auto& point : points) {
        bounds.min_x = std::min(bounds.min_x, point.x);
        bounds.min_y = std::min(bounds.min_y, point.y);
        bounds.min_z = std::min(bounds.min_z, point.z);
        bounds.max_x = std::max(bounds.max_x, point.x);
        bounds.max_y = std::max(bounds.max_y, point.y);
        bounds.max_z = std::max(bounds.max_z, point.z);
    }
    return bounds;
}

template <typename T>
void WriteValue(std::ostream& output, const T& value) {
    output.write(reinterpret_cast<const char*>(&value), sizeof(T));
    if (!output) {
        throw std::runtime_error("Failed while writing LAS file");
    }
}

void WriteBytes(std::ostream& output, const char* bytes, std::size_t size) {
    output.write(bytes, static_cast<std::streamsize>(size));
    if (!output) {
        throw std::runtime_error("Failed while writing LAS file");
    }
}

void WriteFixedString(std::ostream& output, const std::string& value, std::size_t size) {
    std::vector<char> buffer(size, '\0');
    const auto copy_size = std::min(size, value.size());
    std::copy_n(value.begin(), copy_size, buffer.begin());
    WriteBytes(output, buffer.data(), buffer.size());
}

std::pair<std::uint16_t, std::uint16_t> CurrentLasDate() {
    const std::time_t now = std::time(nullptr);
    std::tm local_time{};
#if defined(_WIN32)
    localtime_s(&local_time, &now);
#else
    localtime_r(&now, &local_time);
#endif
    return {
        static_cast<std::uint16_t>(local_time.tm_yday + 1),
        static_cast<std::uint16_t>(local_time.tm_year + 1900),
    };
}

std::int32_t ToLasCoordinate(double value, double offset, double scale) {
    const double scaled = std::round((value - offset) / scale);
    if (scaled < static_cast<double>(std::numeric_limits<std::int32_t>::min()) ||
        scaled > static_cast<double>(std::numeric_limits<std::int32_t>::max())) {
        throw std::runtime_error("Coordinate is outside LAS int32 range; increase las_scale_m");
    }
    return static_cast<std::int32_t>(scaled);
}

}  // namespace

void SaveLasFile(const std::vector<GroundPoint>& points, const LasSaveOptions& options) {
    if (points.empty()) {
        throw std::runtime_error("No points were generated");
    }
    if (points.size() > UINT32_MAX) {
        throw std::runtime_error("LAS 1.2 legacy header supports at most 4,294,967,295 points");
    }
    if (options.las_scale_m <= 0.0) {
        throw std::runtime_error("las_scale_m must be > 0");
    }

    const auto parent = options.output_path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    const Bounds bounds = ComputeBounds(points);
    const auto [creation_day, creation_year] = CurrentLasDate();

    constexpr std::uint16_t header_size = 227;
    constexpr std::uint32_t offset_to_point_data = header_size;
    constexpr std::uint8_t point_data_format = 0;
    constexpr std::uint16_t point_record_length = 20;
    const auto point_count = static_cast<std::uint32_t>(points.size());
    const double offset_x = bounds.min_x;
    const double offset_y = bounds.min_y;
    const double offset_z = bounds.min_z;

    std::ofstream output(options.output_path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Cannot open output LAS file: " + options.output_path.string());
    }

    WriteBytes(output, "LASF", 4);
    WriteValue<std::uint16_t>(output, 0);  // File source ID.
    WriteValue<std::uint16_t>(output, 0);  // Global encoding.
    WriteValue<std::uint32_t>(output, 0);  // Project ID GUID data 1.
    WriteValue<std::uint16_t>(output, 0);  // Project ID GUID data 2.
    WriteValue<std::uint16_t>(output, 0);  // Project ID GUID data 3.
    const std::array<std::uint8_t, 8> guid_tail{};
    WriteBytes(output, reinterpret_cast<const char*>(guid_tail.data()), guid_tail.size());
    WriteValue<std::uint8_t>(output, 1);  // LAS major version.
    WriteValue<std::uint8_t>(output, 2);  // LAS minor version.
    WriteFixedString(output, "VirtualGroundPoints", 32);
    WriteFixedString(output, "Codex LAS writer", 32);
    WriteValue<std::uint16_t>(output, creation_day);
    WriteValue<std::uint16_t>(output, creation_year);
    WriteValue<std::uint16_t>(output, header_size);
    WriteValue<std::uint32_t>(output, offset_to_point_data);
    WriteValue<std::uint32_t>(output, 0);  // Number of variable length records.
    WriteValue<std::uint8_t>(output, point_data_format);
    WriteValue<std::uint16_t>(output, point_record_length);
    WriteValue<std::uint32_t>(output, point_count);
    WriteValue<std::uint32_t>(output, point_count);  // All points are return number 1.
    for (int i = 1; i < 5; ++i) {
        WriteValue<std::uint32_t>(output, 0);
    }
    WriteValue<double>(output, options.las_scale_m);
    WriteValue<double>(output, options.las_scale_m);
    WriteValue<double>(output, options.las_scale_m);
    WriteValue<double>(output, offset_x);
    WriteValue<double>(output, offset_y);
    WriteValue<double>(output, offset_z);
    WriteValue<double>(output, bounds.max_x);
    WriteValue<double>(output, bounds.min_x);
    WriteValue<double>(output, bounds.max_y);
    WriteValue<double>(output, bounds.min_y);
    WriteValue<double>(output, bounds.max_z);
    WriteValue<double>(output, bounds.min_z);

    static_assert(point_record_length == 20, "LAS point format 0 record length must be 20 bytes");
    for (const auto& point : points) {
        WriteValue<std::int32_t>(output, ToLasCoordinate(point.x, offset_x, options.las_scale_m));
        WriteValue<std::int32_t>(output, ToLasCoordinate(point.y, offset_y, options.las_scale_m));
        WriteValue<std::int32_t>(output, ToLasCoordinate(point.z, offset_z, options.las_scale_m));
        WriteValue<std::uint16_t>(output, point.intensity);
        WriteValue<std::uint8_t>(output, 0x09);  // Return number 1, number of returns 1.
        WriteValue<std::uint8_t>(output, point.classification);
        WriteValue<std::int8_t>(output, 0);      // Scan angle rank.
        WriteValue<std::uint8_t>(output, 0);     // User data.
        WriteValue<std::uint16_t>(output, 0);    // Point source ID.
    }
}

}  // namespace virtual_ground
