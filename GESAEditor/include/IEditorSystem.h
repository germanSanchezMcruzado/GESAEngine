#pragma once
#include <string>
#include <vector>

namespace GESA
{
	namespace Editor
	{
		class IEditorSystem
		{
			public:
				IEditorSystem(const std::string& name);
				virtual ~IEditorSystem() = default;

				virtual void onInit() = 0;
				virtual void onDraw() = 0;
				virtual void onDestroy() = 0;

				virtual void addChild(IEditorSystem* child);
				virtual void removeChild(IEditorSystem* child);

				const std::string& getName() const;

				bool isVisible() const;
				void setVisible(bool visible);

				IEditorSystem* getParent() const;
				const std::vector<IEditorSystem*>& getChildren() const;

			protected:
				std::string _name;
				bool _visible = true;
				IEditorSystem* _parent = nullptr;
				std::vector<IEditorSystem*> _children;
		};
	}
}
