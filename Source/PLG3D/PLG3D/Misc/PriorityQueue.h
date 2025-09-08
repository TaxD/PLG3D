#pragma once

#include <queue>
#include <unordered_map>

using namespace std;

template <typename TItem, typename TPriority, typename THash = hash<TItem>>
class TPriorityQueue
{
	struct FNode
	{
		TItem     Item;
		TPriority Priority;
	};

	/// Min-Heap.
	struct FNodeCompare
	{
		bool operator()(const FNode& A, const FNode& B) const
		{
			return A.Priority > B.Priority;
		}
	};

	/// May contain 'stale' items with updated priorities.
	priority_queue<FNode, vector<FNode>, FNodeCompare> Queue;

	/// The existence and actual priority of an item are based on this map.
	unordered_map<TItem, TPriority, THash> ItemMap;

public:
	bool Enqueue(const TItem& Item, const TPriority& Priority)
	{
		if (ItemMap.contains(Item))
		{
			return false;
		}
		Queue.push({Item, Priority});
		ItemMap.emplace(Item, Priority);
		return true;
	}

	TItem Dequeue()
	{
		// If there are stale items at the top of the queue, remove them.
		// Stale item: An item that is in the queue but does not match the priority in ItemMap.
		while (!Queue.empty())
		{
			const FNode& TopNode = Queue.top();
			auto         It      = ItemMap.find(TopNode.Item);

			// If it exists in ItemMap and the priorities match, it's a valid item.
			if (It != ItemMap.end() && It->second == TopNode.Priority)
			{
				break;
			}
			Queue.pop();
		}

		if (Queue.empty()) return TItem();

		const TItem Item = Queue.top().Item;
		Queue.pop();
		ItemMap.erase(Item);

		return Item;
	}


	bool UpdatePriority(const TItem& Item, const TPriority& NewPriority)
	{
		auto It = ItemMap.find(Item);
		if (It == ItemMap.end()) return false;

		// Record the new priority in the map and add the new item to the queue.
		// The existing item in the queue will be treated as 'stale' and removed at the time of Dequeue.
		It->second = NewPriority;
		Queue.push({Item, NewPriority});
		return true;
	}

	int32 Num() const { return ItemMap.size(); }
	bool  IsEmpty() const { return ItemMap.empty(); }
	bool  Contains(const TItem& Item) const { return ItemMap.contains(Item); }

	void Clear()
	{
		Queue = {};
		ItemMap.clear();
	}
};
