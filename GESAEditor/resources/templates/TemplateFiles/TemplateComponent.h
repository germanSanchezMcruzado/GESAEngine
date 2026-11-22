#pragma once
#include "Component.h"
#include "GESAMath.h"
#include "containers/Pool.h"
#include "interfaces/NameFactory.h"
#include "interfaces/IScene.h"

namespace GESA
{
	namespace Scene
	{
		class $ComponentName : public Component
		{

			public:

				$ComponentName() = default;
				~$ComponentName() override = default;

				void onAwake();
                void onStart();
                void onUpdate();
                void onDestroy();

				//Public elements here

			protected:

				//Protected elements here

			private:

				//Private elements here

		};
		
		REGISTER_COMPONENT($ComponentName, 64) //set according to number of components AND size of each
	}
}