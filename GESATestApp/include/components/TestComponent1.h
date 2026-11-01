#pragma once
#include "Component.h"
#include "containers/Pool.h"
#include "interfaces/NameFactory.h"
#include "interfaces/Serializable.h"

namespace GESA
{
	namespace Scene
	{

		class TestComponent1 : public Component
		{	
			SERIALIZABLE(TestComponent1)
			public:

				PROPERTY(int,health,100)
				PROPERTY(float, speed,10.0)
				PROPERTY(std::string, tag,"default");

				void onAwake() override;
				void onStart() override;
				void onUpdate() override;
				void onDestroy() override;
		};
		REGISTER_SERIALIZABLE(TestComponent1)
		REGISTER_COMPONENT(TestComponent1, 128)
	}
}
