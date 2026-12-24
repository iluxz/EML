# Haydee 1 .edith Format (HD_DATA_TXT 300)

## Overview
Haydee 1 `.edith` files are text-based (HD_DATA_TXT 300). Most are UTF-16LE with BOM, but some (like Template.edith) are plain ASCII/UTF-8.

## Structure
```
HD_DATA_TXT 300

edith
{
    content
    {
        Actor ActorName
        {
            frozen false;
            hidden false;
            localx 1.0 0.0 0.0;
            localy 0.0 1.0 0.0;
            localz 0.0 0.0 1.0;
            localw 0.0 0.0 0.0;
            freezex 1.0 0.0 0.0;
            freezey 0.0 1.0 0.0;
            freezez 0.0 0.0 1.0;
            freezew 0.0 0.0 0.0;
            enabled true;
            serial 0;
            locked false;
            active false;
            editorOnly false;

            component ComponentType ComponentName
            {
                enabled true;
                editorOnly false;
                expanded true;
                selected false;
                hidden false;
                localx 1.0 0.0 0.0;
                localy 0.0 1.0 0.0;
                localz 0.0 0.0 1.0;
                localw 0.0 0.0 0.0;
                freezex 1.0 0.0 0.0;
                freezey 0.0 1.0 0.0;
                freezez 0.0 0.0 1.0;
                freezew 0.0 0.0 0.0;
                [component-specific properties...]
            }
        }

        Entry EntryName
        {
            frozen false;
            hidden false;
            localx 1.0 0.0 0.0;
            localy 0.0 1.0 0.0;
            localz -0.0 0.0 1.0;
            localw 0.0 0.0 0.0;
            freezex 1.0 0.0 0.0;
            freezey 0.0 1.0 0.0;
            freezez 0.0 0.0 1.0;
            freezew 0.0 0.0 0.0;
            crouch false;
        }

        Actor ActorName
        {
            ...
            component Travel Travel
            {
                ...
                scene Template;
                entry E_Loop;
                locked false;
                single false;
                lockImage "Items\Common\Lock.png";
            }
            component StaticMesh StaticMesh096
            {
                ...
                mesh "Props\Doors\Door32x64.mesh";
                material "Props\Doors\DoorBlack.mtl";
                scale 1.0;
                dynamic false;
                shadowCast true;
                reflect true;
                stipple false;
                color 255 255 255 255;
            }
            component Compound Compound098
            {
                ...
                dynamic false;
                mass 1.0;
                compound "Props\Doors\Door32x64.compound";
                group STATICS;
                cameraMask true;
                staticMask false;
                physicsMask true;
                ragdollMask true;
                triggerMask false;
                itemMask true;
                pawnMask true;
                pickerMask false;
                waterMask false;
            }
        }

        Director
        {
            ...
        }
    }
}
```

## Transform Format
H1 uses separate vector components:
- `localx 1.0 0.0 0.0;` — X axis of local transform
- `localy 0.0 1.0 0.0;` — Y axis
- `localz 0.0 0.0 1.0;` — Z axis
- `localw 0.0 0.0 0.0;` — position (W)

These combine into a 4x4 matrix:
```
[localx.x, localy.x, localz.x, localw.x]
[localx.y, localy.y, localz.y, localw.y]
[localx.z, localy.z, localz.z, localw.z]
[0,        0,        0,        1      ]
```

H2 uses a flat 16-float array (row-major 4x4 matrix).

## Component Types (H1)
- CSG, CSGSolid — CSG geometry
- StaticMesh — static mesh
- Skeleton — skeleton
- PlayerMesh — player mesh
- Ragdoll — ragdoll physics
- Sound — sound emitter
- Travel — travel point (map transition)
- Compound — physics compound
- Bot — bot/NPC (spawned via right-click → pick bot)
- Director — director graph (attached to actor)

## Director Graph (H1)
H1 uses a text-based director graph with link syntax:
```
link
{
    input <targetNodeIndex> <inputName>;
    output <sourceNodeIndex> <outputName>;
}
```
Button outputs: OnInteract, OnManual, OnRemote
Enable/Disable inputs: Toggle, Enable, Disable, Input

## Key Differences from H2
1. **Text vs Binary**: H1 is text (HD_DATA_TXT 300), H2 is binary (HD_CHUNK)
2. **Director Graph vs Graphite**: H1 uses link syntax, H2 uses node graph with properties
3. **Bots**: H1 uses right-click → pick bot, H2 uses dynamic + bot model
4. **Transforms**: H1 uses separate vectors (localx/y/z/w), H2 uses 4x4 matrix (16 floats)
5. **Components**: H1 has CSG, CSGSolid (CSG geometry), H2 has StaticMesh, StaticUnion
6. **Item/Weapon system**: H1 has .weapon/.item/.equip/.gadget/.potion files, H2 doesn't
7. **Encoding**: H1 is UTF-16LE (BOM) or ASCII, H2 is binary

## H1 Item/Weapon/Equipment Formats
- `.weapon` — weapons with stats (damage, rate, recoil, clip, ammo, etc.)
- `.item` — generic items (crowbar, screw, etc.)
- `.equip` — equipment (mask, vest, visor)
- `.gadget` — gadgets (mine, remote control)
- `.potion` — potions (medkit)
- All in HD_DATA_TXT 300 format (plain text)
- These formats do NOT exist in H2

## Maps Available
- H_Main.edith (40KB) — small test map
- Template.edith (20KB) — template map
- Sec_Caved_recovered.edith (642KB) — recovered map
- H2_Elevator_Test.edith (304KB) — H2 elevator test
- H2_Main_Test.edith (570KB) — H2 main test
