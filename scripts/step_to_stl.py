#!/usr/bin/env python3
"""Convert STEP/IGES/BREP files to binary STL on stdout.

Used by OpenSCAD BREP Edition to import CAD interchange formats.
Requires: OCP (OpenCASCADE Python bindings) via cadquery or standalone.

Usage: step_to_stl.py <input_file> [tolerance] [angular_deflection]

Writes binary STL to stdout. Errors go to stderr.
Exit code 0 on success, 1 on failure.
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path


def load_shape(filepath: str):
    """Load a STEP, IGES, or BREP file and return a TopoDS_Shape."""
    from OCP.BRep import BRep_Builder
    from OCP.BRepTools import BRepTools
    from OCP.IFSelect import IFSelect_RetDone
    from OCP.TopoDS import TopoDS_Shape

    path = Path(filepath)
    ext = path.suffix.lower()

    if ext in {".step", ".stp"}:
        from OCP.STEPControl import STEPControl_Reader

        reader = STEPControl_Reader()
        status = reader.ReadFile(str(path))
        if status != IFSelect_RetDone:
            raise RuntimeError(f"Failed to read STEP file: {path}")
        reader.TransferRoots()
        return reader.OneShape()

    if ext in {".iges", ".igs"}:
        from OCP.IGESControl import IGESControl_Reader

        reader = IGESControl_Reader()
        status = reader.ReadFile(str(path))
        if status != IFSelect_RetDone:
            raise RuntimeError(f"Failed to read IGES file: {path}")
        reader.TransferRoots()
        return reader.OneShape()

    if ext == ".brep":
        builder = BRep_Builder()
        shape = TopoDS_Shape()
        ok = BRepTools.Read_s(shape, str(path), builder)
        if not ok:
            raise RuntimeError(f"Failed to read BREP file: {path}")
        return shape

    raise RuntimeError(f"Unsupported CAD format: {ext}")


def tessellate_and_write_stl(shape, out, tolerance: float = 0.1, angular: float = 0.5):
    """Tessellate shape and write binary STL to file-like object."""
    from OCP.BRep import BRep_Tool
    from OCP.BRepMesh import BRepMesh_IncrementalMesh
    from OCP.TopAbs import TopAbs_FACE
    from OCP.TopExp import TopExp_Explorer
    from OCP.TopLoc import TopLoc_Location
    from OCP.TopoDS import TopoDS

    BRepMesh_IncrementalMesh(shape, tolerance, False, angular, True)

    # Collect all triangles
    triangles = []
    explorer = TopExp_Explorer(shape, TopAbs_FACE)
    while explorer.More():
        face = TopoDS.Face_s(explorer.Current())
        loc = TopLoc_Location()
        tri = BRep_Tool.Triangulation_s(face, loc)
        if tri is None:
            explorer.Next()
            continue
        trsf = loc.Transformation()
        n_tris = tri.NbTriangles()
        for i in range(1, n_tris + 1):
            t = tri.Triangle(i)
            i1, i2, i3 = t.Get()
            p1 = tri.Node(i1).Transformed(trsf)
            p2 = tri.Node(i2).Transformed(trsf)
            p3 = tri.Node(i3).Transformed(trsf)

            # Compute face normal via cross product
            ux, uy, uz = p2.X() - p1.X(), p2.Y() - p1.Y(), p2.Z() - p1.Z()
            vx, vy, vz = p3.X() - p1.X(), p3.Y() - p1.Y(), p3.Z() - p1.Z()
            nx = uy * vz - uz * vy
            ny = uz * vx - ux * vz
            nz = ux * vy - uy * vx
            length = (nx * nx + ny * ny + nz * nz) ** 0.5
            if length > 0:
                nx /= length
                ny /= length
                nz /= length

            triangles.append((nx, ny, nz,
                              p1.X(), p1.Y(), p1.Z(),
                              p2.X(), p2.Y(), p2.Z(),
                              p3.X(), p3.Y(), p3.Z()))
        explorer.Next()

    # Write binary STL
    header = b"\x00" * 80
    out.write(header)
    out.write(struct.pack("<I", len(triangles)))
    for tri_data in triangles:
        out.write(struct.pack("<12fH", *tri_data, 0))


def main():
    if len(sys.argv) < 2:
        print("Usage: step_to_stl.py <input_file> [tolerance] [angular_deflection]",
              file=sys.stderr)
        sys.exit(1)

    filepath = sys.argv[1]
    tolerance = float(sys.argv[2]) if len(sys.argv) > 2 else 0.1
    angular = float(sys.argv[3]) if len(sys.argv) > 3 else 0.5

    try:
        shape = load_shape(filepath)
        # Write binary STL to stdout
        tessellate_and_write_stl(shape, sys.stdout.buffer, tolerance, angular)
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
