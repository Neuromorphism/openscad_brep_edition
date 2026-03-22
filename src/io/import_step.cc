/*
 *  OpenSCAD BREP Edition
 *  STEP/IGES/BREP import via cad_cutter's OCP tessellation pipeline.
 *
 *  Launches scripts/step_to_stl.py to convert CAD interchange formats
 *  (STEP, IGES, BREP) to binary STL, then parses the result into a PolySet.
 *
 *  The converter script uses OpenCASCADE (via OCP Python bindings) for
 *  parametric surface tessellation, preserving geometric fidelity.
 */

#include "io/import.h"

#include <boost/predef.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "core/AST.h"
#include "geometry/PolySet.h"
#include "geometry/PolySetBuilder.h"
#include "utils/printutils.h"

namespace fs = std::filesystem;

// Binary STL facet: 12 floats (normal + 3 vertices) + 2-byte attribute
static constexpr size_t STEP_STL_FACET_BYTES = 4 * 3 * 4 + 2;

static std::string find_converter_script()
{
  // Search order:
  // 1. Next to the OpenSCAD executable (../scripts/step_to_stl.py relative to bin)
  // 2. In the source tree (scripts/step_to_stl.py)
  // 3. Adjacent to import source (../../scripts/step_to_stl.py)

  std::vector<fs::path> candidates;

  // Try the OpenSCAD install/build paths
  auto exe_path = fs::path("/proc/self/exe");
  if (fs::exists(exe_path)) {
    auto exe_dir = fs::read_symlink(exe_path).parent_path();
    candidates.push_back(exe_dir / "scripts" / "step_to_stl.py");
    candidates.push_back(exe_dir / ".." / "scripts" / "step_to_stl.py");
    candidates.push_back(exe_dir / ".." / "share" / "openscad" / "scripts" / "step_to_stl.py");
  }

  // Try relative to current working directory
  candidates.push_back(fs::path("scripts") / "step_to_stl.py");

  for (const auto& path : candidates) {
    if (fs::exists(path)) {
      return fs::canonical(path).string();
    }
  }

  return "step_to_stl.py";  // Fall back to PATH lookup
}

static std::unique_ptr<PolySet> parse_binary_stl_buffer(const std::vector<char>& buf,
                                                         const std::string& source_name,
                                                         const Location& loc)
{
  if (buf.size() < 84) {
    LOG(message_group::Error, loc, "",
        "STEP/IGES/BREP converter produced invalid STL output for '%1$s' (too short: %2$d bytes)",
        source_name, buf.size());
    return PolySet::createEmpty();
  }

  uint32_t num_facets = 0;
  std::memcpy(&num_facets, buf.data() + 80, sizeof(uint32_t));

  size_t expected_size = 84 + static_cast<size_t>(num_facets) * STEP_STL_FACET_BYTES;
  if (buf.size() < expected_size) {
    LOG(message_group::Warning, loc, "",
        "STEP/IGES/BREP converter STL output truncated for '%1$s' (expected %2$d bytes, got %3$d)",
        source_name, expected_size, buf.size());
  }

  PolySetBuilder builder(0, num_facets);
  const char *ptr = buf.data() + 84;
  const char *end = buf.data() + buf.size();

  for (uint32_t i = 0; i < num_facets && (ptr + STEP_STL_FACET_BYTES) <= end; ++i) {
    float data[12];
    std::memcpy(data, ptr, 48);

    // Skip normal (data[0..2]), read vertices (data[3..11])
    Vector3d v1(data[3], data[4], data[5]);
    Vector3d v2(data[6], data[7], data[8]);
    Vector3d v3(data[9], data[10], data[11]);

    builder.appendPolygon({v1, v2, v3});
    ptr += STEP_STL_FACET_BYTES;
  }

  return builder.build();
}

std::unique_ptr<PolySet> import_step(const std::string& filename, const Location& loc,
                                      double tolerance, double angular_deflection)
{
  if (!fs::exists(fs::path(filename))) {
    LOG(message_group::Warning,
        "Can't open import file '%1$s', import() at line %2$d", filename, loc.firstLine());
    return PolySet::createEmpty();
  }

  std::string script = find_converter_script();

  // Build command: python3 step_to_stl.py <file> <tolerance> <angular>
  std::ostringstream cmd;
  cmd << "python3 \"" << script << "\" "
      << "\"" << filename << "\" "
      << tolerance << " "
      << angular_deflection
      << " 2>&1";

  // We need to capture binary output, so use a temp file approach
  // instead of popen (which may mangle binary on some platforms)
  std::string temp_stl;
  {
    auto temp_dir = fs::temp_directory_path();
    auto stem = fs::path(filename).stem().string();
    temp_stl = (temp_dir / (stem + "_openscad_import.stl")).string();
  }

  std::ostringstream cmd2;
  cmd2 << "python3 \"" << script << "\" "
       << "\"" << filename << "\" "
       << tolerance << " "
       << angular_deflection
       << " > \"" << temp_stl << "\" 2>/dev/null";

  int ret = std::system(cmd2.str().c_str());

  if (ret != 0) {
    // Try to capture error message
    std::ostringstream errcmd;
    errcmd << "python3 \"" << script << "\" "
           << "\"" << filename << "\" "
           << tolerance << " "
           << angular_deflection
           << " > /dev/null 2>&1";

    LOG(message_group::Error, loc, "",
        "STEP/IGES/BREP import failed for '%1$s'. "
        "Ensure Python 3 and OCP (cadquery) are installed. "
        "import() at line %2$d",
        filename, loc.firstLine());

    fs::remove(fs::path(temp_stl));
    return PolySet::createEmpty();
  }

  // Read the temp STL file
  std::ifstream stl_file(temp_stl, std::ios::binary | std::ios::ate);
  if (!stl_file.good()) {
    LOG(message_group::Error, loc, "",
        "STEP/IGES/BREP converter produced no output for '%1$s', import() at line %2$d",
        filename, loc.firstLine());
    fs::remove(fs::path(temp_stl));
    return PolySet::createEmpty();
  }

  auto file_size = stl_file.tellg();
  stl_file.seekg(0);
  std::vector<char> buffer(file_size);
  stl_file.read(buffer.data(), file_size);
  stl_file.close();

  // Clean up temp file
  fs::remove(fs::path(temp_stl));

  auto result = parse_binary_stl_buffer(buffer, filename, loc);

  if (result->isEmpty()) {
    LOG(message_group::Warning, loc, "",
        "STEP/IGES/BREP import produced empty geometry for '%1$s', import() at line %2$d",
        filename, loc.firstLine());
  } else {
    LOG(message_group::None,
        "Imported STEP/IGES/BREP '%1$s': %2$d triangles",
        fs::path(filename).filename().string(), result->numFacets());
  }

  return result;
}
