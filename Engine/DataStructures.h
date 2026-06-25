#pragma once
#include <vector>

#define DEFAULT_RESERVE_VALUE 100

struct Handle
{
	unsigned int index;
	unsigned int gen;
};

template <typename T, typename H>
class Pool
{
public:
	Pool(int reserveAmount)
	{
		firstFree = 0;
		data.push_back(T());
		genIndexes.push_back(H());
		data.reserve(reserveAmount);
		genIndexes.reserve(reserveAmount);
	}
	Pool()
	{
		firstFree = 0;
		data.push_back(T());
		genIndexes.push_back(H());
		data.reserve(DEFAULT_RESERVE_VALUE);
		genIndexes.reserve(DEFAULT_RESERVE_VALUE);
	}

	void Reserve(int reserveAmount)
	{
		data.reserve(reserveAmount);
		genIndexes.reserve(reserveAmount);
	}

	H AppendEmpty()
	{
		unsigned int index = firstFree;
		if (index > 0 && index < data.size())
		{
			firstFree = genIndexes[index].index;
		}
		else
		{
			data.push_back(T());
			genIndexes.push_back(H());
			index = data.size() - 1;
		}

		genIndexes[index].index = 4294967295;

		return { index, genIndexes[index].gen };
	}

	H Append(T value)
	{
		H handle = AppendEmpty();
		data[handle.index] = value;

		return handle;
	}

	void Remove(H handle)
	{
		if (handle.index <= 0 || handle.index >= data.size())
			return;

		if (genIndexes[handle.index].gen != handle.gen)
			return;

		genIndexes[handle.index].gen += 1;

		//Consider returning it
		//T removedValue = data[handle.index];

		genIndexes[handle.index].index = firstFree;
		firstFree = handle.index;
	}

	bool HasIndex(unsigned int index)
	{
		if (index <= 0 || index >= data.size())
			return false;

		return genIndexes[index].index == 4294967295;
	}

	//WIP
	bool HasHandle(H handle)
	{
		return true;
	}

	T& Get(H handle)
	{
		return data[handle.index];
	}

	std::vector<T> data;
private:
	unsigned int firstFree;
	std::vector<H> genIndexes;
};


template <typename T, typename H>
class ArrayPool
{
public:
	ArrayPool(){}

	ArrayPool(unsigned int arraySize, unsigned int reserveAmount)
	{
		firstFree = 0;
		data.push_back(T());
		for(unsigned int i = 1; i < arraySize; i++)
		{
				data.push_back({0, 0});
		}
		genIndexes.push_back({0, 0});
		data.reserve(reserveAmount * arraySize);
		genIndexes.reserve(reserveAmount);
		this->arraySize = arraySize;
	}

	ArrayPool(unsigned int arraySize)
	{
		firstFree = 0;
		data.push_back({0, 0});
		for(unsigned int i = 1; i < arraySize; i++)
		{
				data.push_back({0, 0});
		}
		genIndexes.push_back({0, 0});
		data.reserve(DEFAULT_RESERVE_VALUE * arraySize);
		genIndexes.reserve(DEFAULT_RESERVE_VALUE);
		this->arraySize->arraySize;
	}

	//Copy yeah ik 
	void Init(unsigned int arraySize, unsigned int reserveAmount)
	{
		*this = ArrayPool(arraySize, reserveAmount);
	}

	void Init(unsigned int arraySize)
	{
		*this = ArrayPool(arraySize);
	}

	H AppendEmpty()
	{
		unsigned int index = firstFree;
		if (index > 0 && index < genIndexes.size())
		{
			firstFree = genIndexes[index].index;
		}
		else
		{
			data.push_back({0, 0});
			genIndexes.push_back({0, 0});
			index = genIndexes.size() - 1;
			for(unsigned int i = 1; i < arraySize; i++)
			{
				data.push_back({0, 0});
			}
		}

		genIndexes[index].index = 4294967295;

		return { index, genIndexes[index].gen };
	}

	H Append(T value)
	{
		H handle = AppendEmpty();
		data[handle.index] = value;

		return handle;
	}

	void Remove(H handle)
	{
		//genIndexes represent actual array count, data vector includes the data within the array
		if (handle.index <= 0 || handle.index >= genIndexes.size())
			return;

		if (genIndexes[handle.index].gen != handle.gen)
			return;

		genIndexes[handle.index].gen += 1;

		//Consider returning it
		//T removedValue = data[handle.index];

		genIndexes[handle.index].index = firstFree;
		firstFree = handle.index;
	}

	bool HasIndex(unsigned int index)
	{
		if (index <= 0 || index >= genIndexes.size())
			return false;

		
		return genIndexes[index].index == 4294967295;
	}

	//WIP
	bool HasHandle(H handle)
	{
		return true;
	}

	T& Get(H handle, unsigned int index)
	{
		return data[handle.index * arraySize + index];
	}

	void Set(H handle, unsigned int index, T value)
	{
		data[handle.index * arraySize + index] = value;
	}

	std::vector<T> data;
	std::vector<H> genIndexes;
	unsigned int arraySize;
private:
	unsigned int firstFree;
};


