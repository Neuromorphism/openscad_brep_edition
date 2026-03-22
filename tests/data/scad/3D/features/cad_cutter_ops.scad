// Test cad_cutter integration functions

// centroid_center: sphere at (4,4,4) gets centered back to origin
centroid_center() translate([4,4,4]) sphere(5, $fn=20);

// bbox_center with axis: only center along X axis
translate([20,0,0])
  bbox_center(axis="x") translate([10,5,3]) cube([6,4,8]);

// center_origin: center bounding box at origin
translate([40,0,0])
  center_origin() translate([15,15,15]) cube([10,10,10]);

// axis_up: orient longest dimension along Z
translate([60,0,0])
  axis_up(axis="z") cube([30,5,5]);

// fit_max: scale so largest dimension = 20
translate([0,30,0])
  fit_max(size=20) cube([50,10,5]);
