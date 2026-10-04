	#include "Activable.h"

	namespace GESA
	{
		namespace Scene
		{
			bool Activable::getActive() const
			{
				return _active;
			}

			void Activable::setActive(bool a)
			{
				_active = a;

				if (a)
				{
					onActivate();
				}
				else
				{
					onDeactivate();
				}
			}
		}
	}