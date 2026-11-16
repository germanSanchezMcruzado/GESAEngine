#pragma once
#include <vector>

#include "Commands/ICommand.h"

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Base class that holds the logic to execute/undo all the commands. It has a max depth for the stack (the memory that stores all the past commands)
		/// It works using a stack ,for every action the stack pushes it, then for every undo, the stack moves up/down the command memory, doing a complete new action sets the top of teh stack
		/// this is imsportant when you push anew action aside from redo/undo, the stack goes to the top.
		/// </summary>
		class CommandExecutioner
		{
			public:
				CommandExecutioner(uint64_t maxMemory = 64);
				~CommandExecutioner();

				bool undo();//this is for timeline control
				bool redo(); //this is also for timeline control

				bool execute(ICommand* command);//executes new command and resets the top of stack pointer;

				bool canUndo() const;
				bool canRedo() const;

			protected:
				std::vector<ICommand*> _commandStack;
				uint64_t _timelinePointer;
				uint64_t _maxMemory;
		};
	}
}
