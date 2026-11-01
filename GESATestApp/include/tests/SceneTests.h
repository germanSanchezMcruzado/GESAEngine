#pragma once
#include "GESA.h"
#include "components/TestComponent1.h"
#include "interfaces/Log.h"
#include "Scenes.h"

namespace Tests
{
    using namespace GESA::Scene;

	void testCreateAndPopulate()
    {
        GESA_LOG("=== TEST: Create & Populate ===");

        Scenes::load(1);

        for (int i = 0; i < 10; i++)
        {
            std::string name = "entity_" + std::to_string(i);
            IGameObject* go = Scenes::instantiate(name, 1);
            TestComponent1* tc = Scenes::addComponent<TestComponent1>(go);
            tc->health = 100 + i * 10;
            tc->speed = 1.0f + i * 0.5f;
            tc->tag = "tag_" + std::to_string(i);
            GESA_LOG("Created " << name << " | health:" << tc->health << " speed:" << tc->speed << " tag:" << tc->tag);
        }

        Scenes::saveScene(1);
        GESA_LOG("Saved scene bi=1");

        GESA_LOG("=== TEST END ===");
    }

    // En SceneTests.h o donde tengas los tests

    void testLoadFromFile()
    {
        GESA_LOG("=== TEST: Load From File ===");

         Scenes::load(1);
    }
}
