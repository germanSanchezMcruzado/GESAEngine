#include "Activable.h"

namespace GESA
{
	namespace Scene
	{
		bool Activable::getActive() const
		{
			return _finalActive;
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

		void Activable::updateActive(IActivable* parent)
		{
			if (!parent) return;

			bool last = _finalActive;

			//recalculate our active based on the parent
			_finalActive = parent->getActive() & _active;
			
			if (last == _finalActive) return; //nothing changed, no need to recalculate

			//propagate final decission
			if (_finalActive)
			{
				onActivate(); //this should propagate the active (in case its needed)
			}
			else
			{
				onDeactivate();
			}
		}
	}
}