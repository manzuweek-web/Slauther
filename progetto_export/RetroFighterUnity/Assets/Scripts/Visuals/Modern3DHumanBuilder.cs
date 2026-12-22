using System.Collections.Generic;
using UnityEngine;

namespace StreetRetroFighter.Visuals
{
    /// <summary>
    /// Procedural high-detail welded 3D Humanoid SkinnedMeshRenderer builder for modern Unity URP.
    /// Uses realistic athletic proportions (~6.8 heads, Tekken 8 x Naruto Storm Connections silhouette),
    /// smooth 14-sided continuous anatomical rings, welded elbows/knees/neck/jaw, tangents for PBR normal mapping,
    /// and zero boxy primitives.
    /// </summary>
    [RequireComponent(typeof(SkinnedMeshRenderer))]
    public class Modern3DHumanBuilder : MonoBehaviour
    {
        public enum FighterArchetypeMesh
        {
            StreetwearAthletic,  // #01 Nastysean
            HeavyHoodieBrawler,  // #03 SansQlv
            AgileTankGunKata,    // #05 Aledez
            GothicCloakOccult    // #07 Manuelito El Cabron
        }

        [Header("Modern 3D Proportions (~6.8 Heads Realistic Athletic)")]
        public FighterArchetypeMesh Archetype = FighterArchetypeMesh.StreetwearAthletic;
        public Material ModernPbrMaterial;
        [Range(0.9f, 1.15f)] public float HeightScale = 1.0f;

        private const int B_Pelvis = 0, B_Spine = 1, B_Chest = 2, B_Neck = 3, B_Head = 4;
        private const int B_LUpperArm = 5, B_LForearm = 6, B_RUpperArm = 7, B_RForearm = 8;
        private const int B_LThigh = 9, B_LCalf = 10, B_LFoot = 11;
        private const int B_RThigh = 12, B_RCalf = 13, B_RFoot = 14;
        private const int BoneCount = 15;

        [ContextMenu("Build Modern High-Detail 3D Human")]
        public void BuildModernHuman()
        {
            SkinnedMeshRenderer smr = GetComponent<SkinnedMeshRenderer>();
            Transform[] bones = BuildSkeleton();
            Matrix4x4[] bindPoses = new Matrix4x4[BoneCount];
            for (int i = 0; i < BoneCount; i++)
                bindPoses[i] = bones[i].worldToLocalMatrix * transform.localToWorldMatrix;

            var verts = new List<Vector3>();
            var uvs = new List<Vector2>();
            var weights = new List<BoneWeight>();
            var tris = new List<int>();

            float s = HeightScale;
            float bulk = Archetype == FighterArchetypeMesh.HeavyHoodieBrawler ? 1.16f :
                         Archetype == FighterArchetypeMesh.AgileTankGunKata ? 0.90f : 1.02f;
            float legBulk = Archetype == FighterArchetypeMesh.HeavyHoodieBrawler ? 1.10f : 1.04f;

            // 1. High-resolution 14-sided welded Pelvis -> Waist -> Chest -> Shoulders -> Neck -> Sculpted Head
            var coreRings = new (float y, float rx, float rz, float v, int b0, float w0, int b1, float w1)[]
            {
                (0.92f * s, 0.16f * bulk, 0.12f * bulk, 0.44f, B_Pelvis, 1.00f, B_Spine, 0.00f),
                (1.04f * s, 0.15f * bulk, 0.115f * bulk, 0.50f, B_Pelvis, 0.35f, B_Spine, 0.65f),
                (1.22f * s, 0.20f * bulk, 0.135f * bulk, 0.58f, B_Spine,  0.30f, B_Chest, 0.70f),
                (1.38f * s, 0.235f * bulk, 0.145f * bulk, 0.66f, B_Chest, 0.92f, B_Neck,  0.08f),
                (1.46f * s, 0.11f * s,    0.10f * s,    0.70f, B_Chest,  0.25f, B_Neck,  0.75f),
                (1.54f * s, 0.068f * s,   0.072f * s,   0.74f, B_Neck,   0.65f, B_Head,  0.35f),
                (1.59f * s, 0.095f * s,   0.115f * s,   0.79f, B_Head,   1.00f, B_Neck,  0.00f), // Chin/Jaw
                (1.68f * s, 0.115f * s,   0.130f * s,   0.86f, B_Head,   1.00f, B_Neck,  0.00f), // Cheekbones/Brow
                (1.77f * s, 0.110f * s,   0.125f * s,   0.93f, B_Head,   1.00f, B_Neck,  0.00f), // Cranium
                (1.83f * s, 0.062f * s,   0.068f * s,   0.98f, B_Head,   1.00f, B_Neck,  0.00f), // Crown
            };
            AddSmoothLoft(verts, uvs, weights, tris, coreRings, 14, Vector3.zero, true, true);

            // 2. Smooth 12-sided welded Left & Right Legs + Sneakers
            AddLeg(verts, uvs, weights, tris, -0.115f * s, s, legBulk, B_Pelvis, B_LThigh, B_LCalf, B_LFoot);
            AddLeg(verts, uvs, weights, tris, +0.115f * s, s, legBulk, B_Pelvis, B_RThigh, B_RCalf, B_RFoot);

            // 3. Smooth 10-sided welded Left & Right Arms + Sculpted Fists
            AddArm(verts, uvs, weights, tris, -1f, s, bulk, B_Chest, B_LUpperArm, B_LForearm);
            AddArm(verts, uvs, weights, tris, +1f, s, bulk, B_Chest, B_RUpperArm, B_RForearm);

            Mesh mesh = new Mesh { name = $"Modern3D_Human_{Archetype}" };
            mesh.SetVertices(verts);
            mesh.SetUVs(0, uvs);
            mesh.SetTriangles(tris, 0);
            mesh.boneWeights = weights.ToArray();
            mesh.bindposes = bindPoses;
            mesh.RecalculateNormals();
            mesh.RecalculateTangents();
            mesh.RecalculateBounds();

            smr.sharedMesh = mesh;
            smr.bones = bones;
            smr.rootBone = bones[B_Pelvis];
            if (ModernPbrMaterial != null)
                smr.sharedMaterial = ModernPbrMaterial;
        }

        private Transform[] BuildSkeleton()
        {
            Transform old = transform.Find("ModernHumanRig");
            if (old != null) DestroyImmediate(old.gameObject);

            Transform[] b = new Transform[BoneCount];
            float s = HeightScale;
            Transform Make(int idx, string n, Transform p, Vector3 lp)
            {
                var go = new GameObject(n);
                go.transform.SetParent(p, false);
                go.transform.localPosition = lp;
                b[idx] = go.transform;
                return go.transform;
            }

            var root = new GameObject("ModernHumanRig").transform;
            root.SetParent(transform, false);

            var pelvis = Make(B_Pelvis, "Pelvis", root, new Vector3(0, 0.94f * s, 0));
            var spine  = Make(B_Spine,  "Spine",  pelvis, new Vector3(0, 0.18f * s, 0));
            var chest  = Make(B_Chest,  "Chest",  spine,  new Vector3(0, 0.26f * s, 0));
            var neck   = Make(B_Neck,   "Neck",   chest,  new Vector3(0, 0.15f * s, 0));
            Make(B_Head, "Head", neck, new Vector3(0, 0.12f * s, 0));

            var lUA = Make(B_LUpperArm, "L_UpperArm", chest, new Vector3(-0.23f * s, 0.04f * s, 0));
            Make(B_LForearm, "L_Forearm", lUA, new Vector3(-0.26f * s, -0.16f * s, 0));
            var rUA = Make(B_RUpperArm, "R_UpperArm", chest, new Vector3(+0.23f * s, 0.04f * s, 0));
            Make(B_RForearm, "R_Forearm", rUA, new Vector3(+0.26f * s, -0.16f * s, 0));

            var lTh = Make(B_LThigh, "L_Thigh", pelvis, new Vector3(-0.115f * s, -0.02f * s, 0));
            var lCa = Make(B_LCalf,  "L_Calf",  lTh,    new Vector3(0, -0.43f * s, 0));
            Make(B_LFoot, "L_Foot", lCa, new Vector3(0, -0.42f * s, 0.06f * s));

            var rTh = Make(B_RThigh, "R_Thigh", pelvis, new Vector3(+0.115f * s, -0.02f * s, 0));
            var rCa = Make(B_RCalf,  "R_Calf",  rTh,    new Vector3(0, -0.43f * s, 0));
            Make(B_RFoot, "R_Foot", rCa, new Vector3(0, -0.42f * s, 0.06f * s));
            return b;
        }

        private void AddLeg(List<Vector3> verts, List<Vector2> uvs, List<BoneWeight> weights, List<int> tris,
            float hipX, float s, float bulk, int bPelvis, int bThigh, int bCalf, int bFoot)
        {
            var rings = new (float y, float rx, float rz, float v, int b0, float w0, int b1, float w1)[]
            {
                (0.94f * s, 0.105f * bulk, 0.115f * bulk, 0.44f, bPelvis, 0.55f, bThigh, 0.45f),
                (0.72f * s, 0.102f * bulk, 0.108f * bulk, 0.35f, bThigh,  0.95f, bCalf,  0.05f),
                (0.51f * s, 0.092f * bulk, 0.096f * bulk, 0.27f, bThigh,  0.50f, bCalf,  0.50f),
                (0.30f * s, 0.098f * bulk, 0.102f * bulk, 0.18f, bCalf,   0.92f, bFoot,  0.08f),
                (0.14f * s, 0.108f * bulk, 0.115f * bulk, 0.10f, bCalf,   0.55f, bFoot,  0.45f),
                (0.07f * s, 0.082f * s,    0.135f * s,    0.05f, bFoot,   1.00f, bCalf,  0.00f),
                (0.00f * s, 0.090f * s,    0.155f * s,    0.01f, bFoot,   1.00f, bCalf,  0.00f),
            };
            AddSmoothLoft(verts, uvs, weights, tris, rings, 12, new Vector3(hipX, 0f, 0f), true, true, 0.06f * s);
        }

        private void AddArm(List<Vector3> verts, List<Vector2> uvs, List<BoneWeight> weights, List<int> tris,
            float side, float s, float bulk, int bChest, int bUpper, int bFore)
        {
            var pts = new (Vector3 c, float r, float v, int b0, float w0, int b1, float w1)[]
            {
                (new Vector3(side * 0.21f * bulk, 1.38f * s, 0), 0.082f * bulk, 0.66f, bChest, 0.60f, bUpper, 0.40f),
                (new Vector3(side * 0.34f * s,    1.28f * s, 0), 0.072f * bulk, 0.59f, bUpper, 0.95f, bChest, 0.05f),
                (new Vector3(side * 0.45f * s,    1.15f * s, 0), 0.062f * s,    0.52f, bUpper, 0.50f, bFore,  0.50f),
                (new Vector3(side * 0.54f * s,    0.99f * s, 0), 0.056f * s,    0.46f, bFore,  1.00f, bUpper, 0.00f),
                (new Vector3(side * 0.59f * s,    0.86f * s, 0), 0.048f * s,    0.41f, bFore,  1.00f, bUpper, 0.00f),
                (new Vector3(side * 0.62f * s,    0.79f * s, 0.02f * s), 0.064f * s, 0.37f, bFore, 1.00f, bUpper, 0.00f),
            };

            const int sides = 10;
            int baseIdx = verts.Count;
            for (int r = 0; r < pts.Length; r++)
            {
                Vector3 tang = r == 0 ? (pts[1].c - pts[0].c).normalized : (pts[r].c - pts[r - 1].c).normalized;
                Vector3 right = Vector3.Cross(tang, Vector3.forward).normalized;
                if (right.sqrMagnitude < 0.01f) right = Vector3.right;
                Vector3 fwd = Vector3.Cross(right, tang).normalized;

                for (int i = 0; i < sides; i++)
                {
                    float ang = (i / (float)sides) * Mathf.PI * 2f;
                    verts.Add(pts[r].c + (right * Mathf.Cos(ang) + fwd * Mathf.Sin(ang)) * pts[r].r);
                    uvs.Add(new Vector2(i / (float)sides, pts[r].v));
                    weights.Add(new BoneWeight { boneIndex0 = pts[r].b0, weight0 = pts[r].w0, boneIndex1 = pts[r].b1, weight1 = pts[r].w1 });
                }
            }
            Stitch(tris, baseIdx, pts.Length, sides);
            Cap(verts, uvs, weights, tris, baseIdx + (pts.Length - 1) * sides, sides, pts[pts.Length - 1].c, pts[pts.Length - 1].b0, false);
        }

        private void AddSmoothLoft(List<Vector3> verts, List<Vector2> uvs, List<BoneWeight> weights, List<int> tris,
            (float y, float rx, float rz, float v, int b0, float w0, int b1, float w1)[] rings,
            int sides, Vector3 offset, bool capBottom, bool capTop, float footZBias = 0f)
        {
            int baseIdx = verts.Count;
            for (int r = 0; r < rings.Length; r++)
            {
                var rg = rings[r];
                float zShift = (footZBias > 0f && r >= rings.Length - 2) ? footZBias : 0f;
                for (int i = 0; i < sides; i++)
                {
                    float u = i / (float)sides;
                    float ang = u * Mathf.PI * 2f;
                    verts.Add(new Vector3(offset.x - Mathf.Sin(ang) * rg.rx, offset.y + rg.y, offset.z - Mathf.Cos(ang) * rg.rz + zShift));
                    uvs.Add(new Vector2(u, rg.v));
                    weights.Add(new BoneWeight { boneIndex0 = rg.b0, weight0 = rg.w0, boneIndex1 = rg.b1, weight1 = rg.w1 });
                }
            }
            Stitch(tris, baseIdx, rings.Length, sides);
            if (capBottom) Cap(verts, uvs, weights, tris, baseIdx, sides, new Vector3(offset.x, offset.y + rings[0].y, offset.z), rings[0].b0, true);
            if (capTop) Cap(verts, uvs, weights, tris, baseIdx + (rings.Length - 1) * sides, sides, new Vector3(offset.x, offset.y + rings[rings.Length - 1].y, offset.z), rings[rings.Length - 1].b0, false);
        }

        private static void Stitch(List<int> tris, int baseIdx, int ringCount, int sides)
        {
            for (int r = 0; r < ringCount - 1; r++)
            {
                int rowA = baseIdx + r * sides;
                int rowB = baseIdx + (r + 1) * sides;
                for (int i = 0; i < sides; i++)
                {
                    int j = (i + 1) % sides;
                    tris.Add(rowA + i); tris.Add(rowB + i); tris.Add(rowB + j);
                    tris.Add(rowA + i); tris.Add(rowB + j); tris.Add(rowA + j);
                }
            }
        }

        private static void Cap(List<Vector3> verts, List<Vector2> uvs, List<BoneWeight> weights, List<int> tris,
            int ringStart, int sides, Vector3 center, int boneIdx, bool flip)
        {
            int cIdx = verts.Count;
            verts.Add(center);
            uvs.Add(new Vector2(0.5f, flip ? 0f : 1f));
            weights.Add(new BoneWeight { boneIndex0 = boneIdx, weight0 = 1f });
            for (int i = 0; i < sides; i++)
            {
                int j = (i + 1) % sides;
                if (flip) { tris.Add(cIdx); tris.Add(ringStart + j); tris.Add(ringStart + i); }
                else { tris.Add(cIdx); tris.Add(ringStart + i); tris.Add(ringStart + j); }
            }
        }
    }
}
