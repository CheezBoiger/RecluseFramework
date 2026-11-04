// 
#pragma once

#include <Recluse/Types.hpp>

namespace Recluse {


template <typename T>
static void recluseSwap(T& lh, T& rh) 
{
    // TODO: Bad swap, probably want a better one later.
    T temp = lh;
    lh = rh;
    rh = temp;
}


template <typename T>
class GenericCompare 
{
 public:
    virtual ~GenericCompare() { }
    virtual Bool operator() (const T& lh, const T& rh) const = 0;
};

template<typename type_t>
struct compare_equal
{
    bool operator() (const type_t& lh, const type_t& rh) const { return (lh == rh); }
};


template <typename T>
class CompareLess : public GenericCompare<T>
{
public:
    Bool operator() (const T& lh, const T& rh) const override { return lh < rh; }
};

template <typename T>
class CompareLessEqual : public GenericCompare<T>
{
public:
    Bool operator() (const T& lh, const T& rh) const override { return lh <= rh; }
};


template <typename T>
class CompareGreater : public GenericCompare<T>
{
public:
    Bool operator() (const T& lh, const T& rh) const override { return lh > rh; }
};

template <typename T>
class CompareGreaterEqual : public GenericCompare<T>
{
public:
    Bool operator() (const T& lh, const T& rh) const override { return lh >= rh; }
};


template<typename T>
class CompareEqual : public GenericCompare<T>
{
public:
    Bool operator() (const T& lh, const T& rh) const override { return lh == rh; }
};


template<typename IteratorPolicy>
class Iterator
{
public:
    Iterator& operator++()
    {
        return *this;
    }

    Iterator operator++(int)
    {
        Iterator tmp;
        return tmp;
    }
private:
    IteratorPolicy policy;
};
} // Recluse