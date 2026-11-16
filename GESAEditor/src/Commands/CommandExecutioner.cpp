#pragma once
#include "Commands/CommandExecutioner.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Editor
	{
		CommandExecutioner::CommandExecutioner(uint64_t maxMemory)
		{
			_maxMemory = maxMemory;
			_commandStack = std::vector<ICommand*>();//goes to heap, as vector allocates always in heap
			_timelinePointer = UINT64_MAX;
		}

		CommandExecutioner::~CommandExecutioner()
		{
			for (ICommand* c : _commandStack)
			{
				delete c;
			}

			_commandStack.clear();
		}

		//goes from top to botton of stack
		bool CommandExecutioner::undo()
		{
			//if we did not have a timeline pointer or no command was ever executed or the timelinepointer is at 0
			if (_timelinePointer == UINT64_MAX || _commandStack.empty())
			{
				GESA_LOG("CommandExecutioner::undo - cannot undo action");
				return false;
			}
			else
			{
				bool status = _commandStack[_timelinePointer]->undo();
				_timelinePointer--;
				return status;
			}
		}

		//goes up if possible
		bool CommandExecutioner::redo()
		{
			uint64_t next = (_timelinePointer == UINT64_MAX) ? 0 : _timelinePointer + 1;
			if (next >= _commandStack.size())
			{
				GESA_LOG("CommandExecutioner::redo - cannot redo action");
				return false;
			}

			bool status = _commandStack[next]->execute();
			_timelinePointer = next;
			return status;
		}

		//returns to top of stack after executing action
		bool CommandExecutioner::execute(ICommand * c)
		{
			if (!c->execute())
			{
				delete c;
				return false;
			}

			uint64_t start = (_timelinePointer == UINT64_MAX) ? 0 : _timelinePointer + 1;
			if (start < _commandStack.size())
			{
				for (size_t i = start; i < _commandStack.size(); i++)
				{
					delete _commandStack[i];
				}
				_commandStack.erase(_commandStack.begin() + start, _commandStack.end());
			}

			_commandStack.push_back(c);
			if (_commandStack.size() > _maxMemory)
			{
				//we need to eliminate the first one, and move the rest down
				delete _commandStack.front();
				_commandStack.erase(_commandStack.begin());
			}

			_timelinePointer = _commandStack.size() - 1;

			return true;
		}

		bool CommandExecutioner::canUndo() const
		{
			if (_timelinePointer == UINT64_MAX || _commandStack.empty())
			{
				return false;
			}
			return true;
		}

		bool CommandExecutioner::canRedo() const
		{
			uint64_t next = (_timelinePointer == UINT64_MAX) ? 0 : _timelinePointer + 1;
			if (next >= _commandStack.size())
			{
				return false;
			}
			return true;
		}

	}
}