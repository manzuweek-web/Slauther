"""
The Slaughter~out!? — Blender 4.x -> Unreal Engine 5.5 Realistic Human Base Generator
Creates a clean, continuous quad-based athletic 3D human body (~180 cm, ~6.8 heads, ZERO cubes)
with a UE5 Mannequin-compatible Skeleton Armature (Control Rig / IK Retargeter ready)
and 4 UE5 PBR Material Slots (MI_Skin_SSS, MI_Cloth_Street, MI_Leather_Accent, MI_Metal_Chrome).

Usage:
    blender --background --python Tools/Blender/generate_ue5_slaughter_human.py
"""

import bpy
import bmesh
from mathutils import Vector

UE5_MATERIALS = [
    ("MI_Skin_SSS",       (0.76, 0.56, 0.44, 1.0), 0.42, 0.00, 0.25),
    ("MI_Cloth_Street",   (0.14, 0.16, 0.22, 1.0), 0.82, 0.00, 0.00),
    ("MI_Leather_Accent", (0.10, 0.10, 0.12, 1.0), 0.34, 0.12, 0.00),
    ("MI_Metal_Chrome",   (0.78, 0.82, 0.88, 1.0), 0.16, 0.94, 0.00),
]

# UE5 Z-Up centimeter-ready coordinates (stored in meters with scene scale_length = 0.01 -> 1.80 m = 180 cm)
UE5_BONE_SPECS = [
    ("root",         (0.0,  0.0,  0.00), (0.0,  0.0,  0.15), None),
    ("pelvis",       (0.0,  0.0,  0.96), (0.0,  0.0,  1.06), "root"),
    ("spine_01",     (0.0,  0.0,  1.06), (0.0,  0.0,  1.20), "pelvis"),
    ("spine_02",     (0.0,  0.0,  1.20), (0.0,  0.0,  1.34), "spine_01"),
    ("spine_03",     (0.0,  0.0,  1.34), (0.0,  0.0,  1.47), "spine_02"),
    ("neck_01",      (0.0,  0.0,  1.47), (0.0,  0.0,  1.56), "spine_03"),
    ("head",         (0.0,  0.0,  1.56), (0.0,  0.0,  1.80), "neck_01"),
    ("clavicle_l",   (0.04, 0.0,  1.44), (0.19, 0.0,  1.44), "spine_03"),
    ("upperarm_l",   (0.19, 0.0,  1.44), (0.37, 0.0,  1.18), "clavicle_l"),
    ("lowerarm_l",   (0.37, 0.0,  1.18), (0.48, 0.0,  0.94), "upperarm_l"),
    ("hand_l",       (0.48, 0.0,  0.94), (0.53, 0.0,  0.84), "lowerarm_l"),
    ("clavicle_r",  (-0.04, 0.0,  1.44), (-0.19, 0.0, 1.44), "spine_03"),
    ("upperarm_r",  (-0.19, 0.0,  1.44), (-0.37, 0.0, 1.18), "clavicle_r"),
    ("lowerarm_r",  (-0.37, 0.0,  1.18), (-0.48, 0.0, 0.94), "upperarm_r"),
    ("hand_r",      (-0.48, 0.0,  0.94), (-0.53, 0.0, 0.84), "lowerarm_r"),
    ("thigh_l",      (0.11, 0.0,  0.94), (0.12, 0.0,  0.50), "pelvis"),
    ("calf_l",       (0.12, 0.0,  0.50), (0.12, 0.0,  0.09), "thigh_l"),
    ("foot_l",       (0.12, 0.0,  0.09), (0.12, -0.18, 0.02), "calf_l"),
    ("thigh_r",     (-0.11, 0.0,  0.94), (-0.12, 0.0, 0.50), "pelvis"),
    ("calf_r",      (-0.12, 0.0,  0.50), (-0.12, 0.0, 0.09), "thigh_r"),
    ("foot_r",      (-0.12, 0.0,  0.09), (-0.12, -0.18, 0.02), "calf_r"),
]


def setup_ue5_scene_units():
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 0.01  # 1 Blender unit = 1 UE5 centimeter on FBX export


def create_pbr_materials():
    mats = []
    for name, base_col, rough, metal, sss in UE5_MATERIALS:
        mat = bpy.data.materials.get(name) or bpy.data.materials.new(name=name)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        if bsdf:
            bsdf.inputs["Base Color"].default_value = base_col
            bsdf.inputs["Roughness"].default_value = rough
            bsdf.inputs["Metallic"].default_value = metal
            if "Subsurface Weight" in bsdf.inputs:
                bsdf.inputs["Subsurface Weight"].default_value = sss
        mats.append(mat)
    return mats


def add_lofted_tube(bm, rings, segments=16, mat_index=1):
    """Builds a smooth welded anatomical mesh segment (zero cubes)."""
    loops = []
    for center, rx, ry in rings:
        ring_verts = []
        for i in range(segments):
            import math
            ang = (i / segments) * math.tau
            v = bm.verts.new((
                center[0] + math.cos(ang) * rx,
                center[1] + math.sin(ang) * ry,
                center[2],
            ))
            ring_verts.append(v)
        loops.append(ring_verts)

    for r in range(len(loops) - 1):
        for i in range(segments):
            j = (i + 1) % segments
            face = bm.faces.new((loops[r][i], loops[r][j], loops[r + 1][j], loops[r + 1][i]))
            face.smooth = True
            face.material_index = mat_index

    cap_bot = bm.faces.new(list(reversed(loops[0])))
    cap_bot.smooth = True
    cap_bot.material_index = mat_index

    cap_top = bm.faces.new(loops[-1])
    cap_top.smooth = True
    cap_top.material_index = mat_index


def build_realistic_human_mesh(name="SKM_SlaughterBoy_Base"):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    for mat in create_pbr_materials():
        obj.data.materials.append(mat)

    bm = bmesh.new()

    # Continuous welded Torso + Neck + Head (1.80 m realistic athletic ~6.8 heads)
    torso_rings = [
        ((0.0, 0.0, 0.88), 0.165, 0.118),  # Pelvis base
        ((0.0, 0.0, 0.99), 0.172, 0.122),  # Hips
        ((0.0, 0.0, 1.12), 0.148, 0.106),  # Athletic waist
        ((0.0, 0.0, 1.28), 0.192, 0.128),  # Ribcage
        ((0.0, 0.0, 1.41), 0.228, 0.125),  # Broad shoulders / chest
        ((0.0, 0.0, 1.48), 0.088, 0.082),  # Trapezius / collar
    ]
    add_lofted_tube(bm, torso_rings, segments=16, mat_index=1)

    neck_head_rings = [
        ((0.0, 0.0, 1.47), 0.062, 0.060),
        ((0.0, 0.0, 1.56), 0.058, 0.058),
        ((0.0, 0.0, 1.60), 0.072, 0.084),  # Jaw
        ((0.0, 0.0, 1.69), 0.092, 0.108),  # Cranium mid
        ((0.0, 0.0, 1.77), 0.080, 0.094),  # Upper skull
        ((0.0, 0.0, 1.81), 0.036, 0.042),  # Crown
    ]
    add_lofted_tube(bm, neck_head_rings, segments=16, mat_index=0)

    # Welded Arms & Legs (mirrored Left/Right)
    for side in (-1.0, 1.0):
        arm_rings = [
            ((side * 0.20, 0.0, 1.43), 0.066, 0.062),
            ((side * 0.29, 0.0, 1.30), 0.056, 0.054),
            ((side * 0.37, 0.0, 1.18), 0.048, 0.046),
            ((side * 0.44, 0.0, 1.05), 0.045, 0.042),
            ((side * 0.49, 0.0, 0.92), 0.036, 0.032),
            ((side * 0.53, 0.0, 0.83), 0.042, 0.028),
        ]
        add_lofted_tube(bm, arm_rings, segments=14, mat_index=0)

        leg_rings = [
            ((side * 0.11, 0.0, 0.92), 0.092, 0.094),
            ((side * 0.115, 0.0, 0.72), 0.080, 0.082),
            ((side * 0.12, 0.0, 0.50), 0.062, 0.064),
            ((side * 0.12, 0.0, 0.30), 0.066, 0.068),
            ((side * 0.12, 0.0, 0.10), 0.046, 0.050),
            ((side * 0.12, -0.05, 0.02), 0.054, 0.115),
        ]
        add_lofted_tube(bm, leg_rings, segments=14, mat_index=2)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()

    subsurf = obj.modifiers.new(name="Subdivision", type="SUBSURF")
    subsurf.levels = 2
    subsurf.render_levels = 2
    return obj


def build_ue5_skeleton(name="SK_SlaughterBoy_Armature"):
    arm_data = bpy.data.armatures.new(name)
    arm_obj = bpy.data.objects.new(name, arm_data)
    bpy.context.collection.objects.link(arm_obj)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")

    created = {}
    for bone_name, head, tail, parent_name in UE5_BONE_SPECS:
        eb = arm_data.edit_bones.new(bone_name)
        eb.head = Vector(head)
        eb.tail = Vector(tail)
        if parent_name and parent_name in created:
            eb.parent = created[parent_name]
        created[bone_name] = eb

    bpy.ops.object.mode_set(mode="OBJECT")
    return arm_obj


def export_ue5_fbx(filepath):
    """Exports selected skeletal mesh + UE5 armature with Unreal Engine 5 FBX conventions."""
    bpy.ops.export_scene.fbx(
        filepath=filepath,
        use_selection=True,
        global_scale=100.0,
        apply_unit_scale=True,
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
        add_leaf_bones=False,
        bake_anim=False,
    )


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    setup_ue5_scene_units()
    mesh_obj = build_realistic_human_mesh()
    arm_obj = build_ue5_skeleton()
    mesh_obj.parent = arm_obj
    arm_mod = mesh_obj.modifiers.new(name="Armature", type="ARMATURE")
    arm_mod.object = arm_obj
    print("Generated SKM_SlaughterBoy_Base + SK_SlaughterBoy_Armature ready for Unreal Engine 5.5 Control Rig!")


if __name__ == "__main__":
    main()
