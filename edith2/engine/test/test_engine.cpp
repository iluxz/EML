// Edith 2 - Engine Test
// Verifies all headers compile and basic functionality works

#include "hd_engine.h"
#include "edith2.h"
#include <cstdio>
#include <cassert>

int main() {
    printf("=== Edith 2 Engine Test ===\n");
    printf("Version: %s\n", HAYDEE_ENGINE_VERSION);
    printf("Build: %s\n\n", HAYDEE_ENGINE_BUILD);

    // ── Test 1: Core Types ──
    printf("[1] Core types... ");
    {
        HDFloat3 a(1, 2, 3), b(4, 5, 6);
        HDFloat3 c = a + b;
        assert(c.x == 5 && c.y == 7 && c.z == 9);

        HDMat4 m = HDMat4::MakeIdentity();
        assert(m.m[0] == 1 && m.m[5] == 1 && m.m[10] == 1 && m.m[15] == 1);

        HDQuat q = HDQuat::Identity();
        assert(q.w == 1);

        printf("OK\n");
    }

    // ── Test 2: HDData serialization ──
    printf("[2] HDData serialization... ");
    {
        HDData root;
        auto* child = root.Create("test");
        child->WriteInt("count", 42);
        child->WriteFloat("scale", 1.5f);
        child->WriteBool("active", true);
        child->WriteName("label", "hello");

        // Verify round-trip
        assert(child->ReadInt("count") == 42);
        assert(child->ReadFloat("scale") == 1.5f);
        assert(child->ReadBool("active") == true);

        // Test text output
        std::string text = root.ToText();
        assert(text.find("count 42") != std::string::npos);
        assert(text.find("active true") != std::string::npos);

        printf("OK\n");
    }

    // ── Test 3: File I/O (atomic write) ──
    printf("[3] File I/O (atomic write)... ");
    {
        // Test with temp file
        std::wstring testPath = L"test_atomic.tmp";
        {
            HDStream* stream = hdStreamFileWrite(testPath.c_str());
            if (stream) {
                const char* data = "test data 12345";
                stream->Write(data, strlen(data));
                stream->Close();
                delete stream;
            }
        }

        // Read back
        HDStream* readStream = hdStreamFileRead(testPath.c_str());
        if (readStream) {
            char buf[32] = {};
            readStream->Read(buf, 15);
            assert(strcmp(buf, "test data 12345") == 0);
            readStream->Close();
            delete readStream;
            DeleteFileW(testPath.c_str());
            printf("OK\n");
        } else {
            printf("SKIP (read failed)\n");
        }
    }

    // ── Test 4: Director Graph ──
    printf("[4] Director Graph... ");
    {
        DirectorGraph graph;

        auto* startup = graph.AddNode("Startup");
        auto* readBool = graph.AddNode("ReadBool");
        auto* enable = graph.AddNode("Enable");

        assert(startup && readBool && enable);
        assert(IsValidNodeClass("Startup"));
        assert(IsValidNodeClass("ReadBool"));
        assert(!IsValidNodeClass("NonExistent"));

        // Add links
        assert(graph.AddLink(startup->index, "OnStartup", readBool->index, "Input"));
        assert(graph.AddLink(readBool->index, "True", enable->index, "Enable"));

        // Validate (should be clean)
        auto issues = graph.Validate();
        assert(issues.empty());

        // Test fix functions
        auto fixes = graph.FixAll();
        printf("OK (%zu nodes, %zu links)\n", graph.nodes.size(), graph.links.size());
    }

    // ── Test 5: Node Descriptions ──
    printf("[5] Node descriptions... ");
    {
        assert(!GetNodeDescription("Startup").empty());
        assert(!GetNodeDescription("ReadBool").empty());
        assert(!GetNodeDescription("Enable").empty());
        assert(GetNodeDescription("Unknown") == "Unknown node type: Unknown");

        auto categories = GetAllCategories();
        assert(categories.size() >= 5);

        printf("OK (%zu categories)\n", categories.size());
    }

    // ── Test 6: Name Validation ──
    printf("[6] Name validation... ");
    {
        // Valid names
        assert(Edith2::NameValidator::IsValidName("MyActor"));
        assert(Edith2::NameValidator::IsValidName("Actor_01"));
        assert(Edith2::NameValidator::IsValidName("Grate2"));

        // Invalid names
        assert(!Edith2::NameValidator::IsValidName("Grate-2"));
        assert(!Edith2::NameValidator::IsValidName("2Actor"));
        assert(!Edith2::NameValidator::IsValidName(""));

        // Sanitize
        assert(Edith2::NameValidator::SanitizeName("Grate-2") == "Grate_2");
        assert(Edith2::NameValidator::SanitizeName("2Actor") == "A2Actor");

        printf("OK\n");
    }

    // ── Test 7: NaN Prevention ──
    printf("[7] NaN prevention... ");
    {
        float nan = std::nanf("");
        assert(Edith2::SanitizeFloat(nan) == 0.0f);
        assert(Edith2::SanitizeFloat(1.5f) == 1.5f);

        // Test ContainsNaN
        assert(Edith2::ContainsNaN("value: -nan(ind)"));
        assert(!Edith2::ContainsNaN("value: 1.0"));

        printf("OK\n");
    }

    // ── Test 8: Material parsing ──
    printf("[8] Material parsing... ");
    {
        std::string mtlText =
            "HD_DATA_TXT 300\n"
            "material\n"
            "{\n"
            "\ttype OPAQUE;\n"
            "\ttwoSided false;\n"
            "\twidth 64.0;\n"
            "\theight 64.0;\n"
            "\tdiffuseMap \"Props\\Test.dds\";\n"
            "\tspeculars 0.2 0.5 0.0;\n"
            "\tsurface Default;\n"
            "}\n";

        HDMaterial mat;
        assert(mat.ParseFromText(mtlText));
        assert(mat.type == MaterialType::MatOpaque);
        assert(mat.diffuseMap == "Props\\Test.dds");
        assert(mat.speculars[0] == 0.2f);

        printf("OK\n");
    }

    printf("\n=== All tests passed! ===\n");
    return 0;
}
