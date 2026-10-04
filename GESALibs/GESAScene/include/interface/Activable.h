#pragma once
#include "interfaces/IScene.h"

namespace GESA
{
	namespace Scene
	{
		class Activable : public virtual IActivable
		{
			public:
				Activable() = default;

				void setActive(bool active) override;
				bool getActive() const override;

			private:

				bool _active = true;

		};
	}
}