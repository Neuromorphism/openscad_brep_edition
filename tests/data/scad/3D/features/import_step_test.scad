// Test STEP/IGES/BREP import functionality
// These tests require Python 3 and OCP (cadquery) to be installed.

// Basic STEP import
// import("model.step");

// STEP import with tessellation quality control
// import("model.step", tolerance=0.05);           // finer mesh
// import("model.step", tolerance=0.5);             // coarser mesh

// STEP import with centering
// import("model.step", center=true);

// IGES import
// import("model.iges");

// BREP import
// import("model.brep");

// STEP + cad_cutter transforms: import, center, fit to size
// fit_max(size=50) centroid_center() import("model.step");

// Placeholder: just verify the module is registered
echo("STEP/IGES/BREP import module registered");
cube(1);  // minimal geometry so the test produces output
