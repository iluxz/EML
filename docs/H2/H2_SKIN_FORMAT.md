# Haydee 2 .skin Format (Skeletal Animation)

## Overview
Haydee 2 `.skin` files define skeletal animation data for skinned meshes. They use the `HD_CHUNK` container format.

## Structure
Each .skin file is a single HD_CHUNK with 5 fields:

| Field | Type/Size | Description |
|-------|-----------|-------------|
| skin | 0 (null) | Type marker |
| numWeights | 4 (int) | Number of weight entries (one per vertex) |
| numBinds | 4 (int) | Number of bone bindings |
| weights | variable (binary) | Vertex weight data |
| binds | variable (binary) | Bone binding data |

## Weights Data
- `numWeights` entries, each 20 bytes (5 x 4 bytes)
- Each entry: 4 floats (bone influence weights, up to 4 bones per vertex) + 1 uint32
- Weights typically sum to 1.0 (e.g. 0.8988 + 0.1012 = 1.0)
- The 5th uint32 field's purpose is not yet determined (possibly padding or vertex index)
- Total size: numWeights * 20 bytes

## Binds Data
- `numBinds` bone entries, each 32 bytes
- Some entries contain null-terminated ASCII bone names (e.g. "SK_L_Calf", "SK_Chest", "SK_Hips")
- Other entries contain binary data (likely bone matrices or transform data)
- Bone naming convention: `SK_` prefix for skeleton bones, `ASK_` prefix for additional/attachment bones
- Bone names observed: SK_L_Calf, SK_Chest, SK_Spine, SK_Neck, SK_Head, SK_L_Arm, SK_R_Arm, SK_L_Thigh, SK_R_Thigh, etc. (71+ bones)

## Notes
- Player.skin has 5462 weights (matching Player.mesh's 5462 vertices)
- numBinds: 71 (matching the number of bones in the Haydee character skeleton)
- The exact weight-to-bone mapping format is still being reverse-engineered
- The .skin format is similar to Haydee 1's .skin format (which was also HD_CHUNK)
