#pragma once

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Interface class that contians the tempalte for command undoing/doing
		/// </summary>
		class ICommand
		{
			public:
				virtual ~ICommand() = default;
				virtual bool undo() = 0;
				virtual bool execute() = 0;
		};
	}
}