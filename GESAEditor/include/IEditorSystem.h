#pragma once
#include <string>
#include <vector>

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Base class for all the editor gui elements, only important thing is that this class has children and init,draw and destroy methods (empty)
		/// </summary>
		class IEditorSystem
		{
			public:
				IEditorSystem();
				virtual ~IEditorSystem() = default;

				virtual void onInit() = 0;
				virtual void onDraw() = 0;
				virtual void onDestroy() = 0;

				virtual void addChild(IEditorSystem* child);
				virtual void removeChild(IEditorSystem* child);

				bool isVisible() const;
				void setVisible(bool visible);

				IEditorSystem* getParent() const;
				const std::vector<IEditorSystem*>& getChildren() const;

			protected:
				bool _visible = true;
				IEditorSystem* _parent = nullptr;
				std::vector<IEditorSystem*> _children;
		};
	}
}
