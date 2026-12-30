// Recluse v2.0 (c) All rights reserved.
#ifndef RECLUSE_UTILITY_HPP
#define RECLUSE_UTILITY_HPP 

#pragma once

#include <Recluse/Types.hpp>
#include <Recluse/Serialization/Hasher.hpp>
#include <Recluse/Math/MathCommons.hpp>

#include "RecluseFramework_exports.hpp"
#include <limits>
#include <map>
#include <type_traits>
#include <utility>

namespace Recluse {

#define R_TEXT(d) #d

// Macro used to deprecate any functionality within the framework api.
#define R_DEPRECATED_FUNCTION(str) [[deprecated(str)]]

class reference_t
{
public:
    reference_t()
        : m_ref(0) { add(1); }
    ~reference_t() { release(); }

    reference_t(const reference_t& ref)
        : m_ref(ref.m_ref) {}
    reference_t(reference_t&& ref) noexcept
        : m_ref(ref.m_ref) {
        ref.m_ref = 0;
    }

    reference_t& operator=(const reference_t& ref)
    {
        if (this != &ref)
            m_ref = ref.m_ref;
        return (*this);
    }

    reference_t& operator=(reference_t&& ref) noexcept
    {
        if (this != &ref)
        {
            m_ref = ref.m_ref;
            ref.m_ref = 0;
        }
        return (*this);
    }

    reference_t& operator=(I32 ref)
    {
        m_ref = Math::maximum<I32>(0, ref);
        return (*this);
    }

    void            add(U32 addition = 1)
    {
        const I32 maximum = std::numeric_limits<I32>::max();
        if (m_ref >= maximum || addition > static_cast<U32>(maximum - m_ref))
            m_ref = maximum;
        else
            m_ref += static_cast<I32>(addition);
    }
    I32             release(U32 sub = 1)
    {
        if (sub == 0)
            return m_ref;
        if (sub >= static_cast<U32>(m_ref))
            m_ref = 0;
        else
            m_ref -= static_cast<I32>(sub);
        return m_ref;
    }
    I32             get() const { return m_ref; }
    Bool            has_references() const { return (m_ref != 0); }
    void            reset() { m_ref = 0; }
private:
    I32 m_ref;
};


template<typename object_t>
class ref_t : public reference_t
{
public:
    ref_t()
        : reference_t()
    { }

    ref_t(const object_t& obj)
        : reference_t()
        , m_obj(obj)
    { }

    ref_t(object_t&& obj)
        : reference_t()
        , m_obj(std::move(obj))
    { }

    ref_t(const ref_t& ref)
        : reference_t(ref)
        , m_obj(ref.m_obj)
    { }

    ref_t(ref_t&& ref) noexcept(std::is_nothrow_move_constructible_v<object_t>)
        : reference_t(std::move(ref))
        , m_obj(std::move(ref.m_obj))
    { }

    ref_t& operator=(const ref_t& ref)
    {
        if (this != &ref)
        {
            reference_t::operator=(ref);
            m_obj = ref.m_obj;
        }
        return (*this);
    }

    ref_t& operator=(ref_t&& ref) noexcept(std::is_nothrow_move_assignable_v<object_t>)
    {
        if (this != &ref)
        {
            reference_t::operator=(std::move(ref));
            m_obj = std::move(ref.m_obj);
        }
        return (*this);
    }

    ref_t& operator=(const object_t& obj)
    {
        reference_t::operator=(0);
        m_obj = obj;
        return (*this);
    }

    ref_t& operator=(object_t&& obj)
    {
        reference_t::operator=(0);
        m_obj = std::move(obj);
        return (*this);
    }

    object_t& get() { return m_obj; }
    const object_t& get() const { return m_obj; }
    I32 get_reference_count() const { return reference_t::get(); }

    object_t& operator()() { return m_obj; }
    const object_t& operator()() const { return m_obj; }

private:
    object_t m_obj;
};


// Shared Reference counter object. To handle references of a shared object.
class shared_reference_t
{
public:
    shared_reference_t()
        : m_count(nullptr)
    {
    }

    shared_reference_t(const shared_reference_t& ref) { m_count = ref.m_count; if (m_count) increment(); }
    shared_reference_t(shared_reference_t&& ref) noexcept { m_count = ref.m_count; ref.m_count = nullptr; }

    shared_reference_t& operator=(const shared_reference_t& ref)
    {
        m_count = ref.m_count;
        increment();
        return (*this);
    }

    shared_reference_t& operator=(shared_reference_t&& ref) noexcept
    {
        m_count = ref.m_count;
        ref.m_count = nullptr;
        return (*this);
    }

    virtual ~shared_reference_t()
    {
        if (has_no_references())
        {
            if (m_count)
                delete m_count;
            m_count = nullptr;
        }
    }

    U32 get_count() const { return (m_count ? *m_count : 0);  }
    U32 operator()() const { return get_count(); }

    // Add a reference to the counter. Increments the counter value by one.
    void add() 
    {
        if (!m_count)
            m_count = new U32(0);
        increment(); 
    }

    // Release by decrementing the reference counter on this object. Returns the 
    // result of the decrement. Returns 0 if this reference counter has no more reference, or was already released.
    // Try not to call this manually if there are more than one reference counters referencing the same object!
    U32  release() 
    { 
        if (!m_count) return 0;
        decrement();
        return get_count(); 
    }

    Bool has_references() const { return m_count ? (get_count() > 0) : false; }
    Bool has_no_references() const { return !has_references(); }

    //RefCount<T> operator=(const T& data) { return RefCount<T>(); }
protected:
    // Should only call these functions if the object that encapsulates it, needs to remove the counter itself.
    Bool has_counter() { return m_count; }
    void release_counter_reference() { m_count = nullptr; }
    void reset() { if (m_count) *m_count = 0; }

private:
    void increment() { ++(*m_count); }
    void decrement() { if ((*m_count) > 0) --(*m_count); }
    U32* m_count;
};


template<typename ClassT>
class DefaultDeleter
{
public:
    void operator()(ClassT* ptr)
    {
        delete ptr;
    }
};


template<typename ClassT>
class DefaultDeleter<ClassT[]>
{
public:
    void operator()(ClassT* ptr)
    {
        delete[] ptr;
    }
};


// Smart pointer system that handles if a pointer is fully released.
// Keeps track of all pointer references.
template<typename ClassT, typename Deleter = DefaultDeleter<ClassT>>
class SmartPtr : public shared_reference_t
{
public:
    SmartPtr(ClassT* pData = nullptr, Deleter deleter = Deleter())
        : m_pData(pData)
        , m_deleter(deleter)
        , shared_reference_t()
    {
        if (m_pData)
            add();
    }

    SmartPtr(const SmartPtr& sp)
        : shared_reference_t(sp)
    {
        m_pData = sp.m_pData;
        m_deleter = sp.m_deleter;
    }

    SmartPtr(SmartPtr&& sp)
        : shared_reference_t(static_cast<shared_reference_t&&>(sp))
    {
        m_pData = sp.m_pData;
        m_deleter = sp.m_deleter;
        sp.m_pData = nullptr;
    }

    ~SmartPtr()
    {
        release();
    }
    
    // Release a reference to the smart pointer object.
    // This needs to be called for smart pointers, DO NOT CALL 
    // ReferenceCounter::release() by itself, otherwise it will only decrement
    // the counter, without cleaning up the object (which means you will defer the 
    // deletion of this object until counter is 0, towards the destruction of the smart pointer.)
    U32 release()
    {
        U32 count = SharedReferenceCounter::release();
        if (count == 0 && m_pData)
        {
            m_deleter(m_pData);
        }
        releaseCounterReference();
        m_pData = nullptr;
        return count;
    }

    ClassT* raw() { return m_pData; }
    const ClassT* raw() const { return m_pData; }
    const ClassT* operator()() const { return m_pData; }
    const ClassT* operator->() const { return m_pData; }
    ClassT* operator->() { return m_pData; }
    ClassT* operator()() { return m_pData; }
    ClassT& operator[](U64 i) { return m_pData[i]; }
    const ClassT& operator[](U64 i) const { return m_pData[i]; }
    Bool operator!() const { return !(m_pData); }
    //Bool operator==(const SmartPtr<ClassT>& rh) const { return (m_pData == rh.m_pData); }
    //Bool operator!=(const SmartPtr<ClassT>& rh) const { return (m_pData != rh.m_pData); }

    ClassT& operator*() { return *m_pData; }
    const ClassT& operator*() const { return *m_pData; }

    operator ClassT* () { return m_pData; }
    operator const ClassT* () const { return m_pData; }

    SmartPtr& operator=(ClassT* ptr)
    {
        m_deleter = Deleter();
        if (m_pData != ptr)
        { 
            reset();
            add();
        }
        m_pData = ptr;
        return (*this);
    }

    SmartPtr& operator=(const SmartPtr& sp)
    {
        SharedReferenceCounter::operator=(sp);
        m_deleter = sp.m_deleter;
        m_pData = sp.m_pData;
        return (*this);
    }

    SmartPtr& operator=(SmartPtr&& sp) noexcept
    {
        SharedReferenceCounter::operator=(static_cast<SharedReferenceCounter&&>(sp));
        m_deleter = sp.m_deleter;
        m_pData = sp.m_pData;
        sp.m_pData = nullptr;
        return (*this);
    }

private:
    ClassT*             m_pData;
    Deleter             m_deleter;
};


// Make a smart pointer object. This might seem redundant though...
template<typename ClassT, typename Deleter = DefaultDeleter<ClassT>>
constexpr SmartPtr<ClassT, Deleter> makeSmartPtr(ClassT* pData, Deleter deleter = Deleter())
{   
    SmartPtr<ClassT, Deleter> ptr(pData, deleter);
    return static_cast<SmartPtr<ClassT, Deleter>&&>(ptr);
}


// Simpler reference object. This simply holds the object and tracks the number of references, but will not release it
// if the counter hits 0!
template<typename ClassT>
class SharedReferenceObject : public shared_reference_t
{
public:
    SharedReferenceObject()
    {

    }

    SharedReferenceObject(const ClassT dat)
        : m_dat(dat) { add(); }

    ~SharedReferenceObject()
    {
        release();
    }

    SharedReferenceObject(const SharedReferenceObject& obj)
        : shared_reference_t(obj)
    {
        m_dat = obj.m_dat;
        add();
    }

    SharedReferenceObject(SharedReferenceObject&& obj)
        : shared_reference_t(std::move(obj))
    {
        m_dat = obj.m_dat;
    }

    SharedReferenceObject& operator=(const SharedReferenceObject& obj)
    {
        shared_reference_t::operator=(obj);
        m_dat = obj.m_dat;
        return (*this);
    }

    SharedReferenceObject& operator=(SharedReferenceObject&& obj)
    {
        shared_reference_t::operator=(obj);
        m_dat = obj.m_dat;
        return (*this);
    }

    const ClassT& operator()() const { return m_dat; }
    ClassT& operator()() { return m_dat; }
    const ClassT& operator*() const { return m_dat; }
    ClassT& operator*() { return m_dat; }

private:
    ClassT m_dat;
};


template<typename ClassT>
SharedReferenceObject<ClassT> makeSharedReference(const ClassT data)
{
    return SharedReferenceObject<ClassT>(data);
}


class ICastableObject
{
public:
    template<typename Type>
    R_FORCE_INLINE Type* castTo()
    {
        return static_cast<Type*>(this);
    }

    template<typename Type>
    R_FORCE_INLINE const Type* castTo() const
    {
        return static_cast<const Type*>(this);
    }
};


constexpr R_FORCE_INLINE U64 makeBitset64(U64 offset, U64 size, U64 value)
{
    return ((value & ~(0xFFFFFFFFFFFFFFFF << size)) << offset);
}

constexpr R_FORCE_INLINE U32 makeBitset32(U32 offset, U32 size, U32 value)
{
    return ((value & ~(0xFFFFFFFF << size)) << offset);
}

class BitSetter32
{
public:
    BitSetter32() : m_bits(0), m_base(0) { }
    ~BitSetter32() { }

    // 32bit.
    uint append(uint size, uint value) 
    { 
        m_bits |= makeBitset32(m_base, size, value); 
        m_base += size; 
        return m_base; 
    }

    uint getValue() const { return m_bits; }    
private:
    uint m_bits;
    uint m_base;
};

class PacketBuilder
{
public:
    explicit PacketBuilder(void* ptr) : ptr(reinterpret_cast<UPtr>(ptr)) { }
    explicit PacketBuilder(UPtr ptr) : ptr(ptr){ }

    template<typename Type>
    Type* write(const Type& t = { }, I32 offsetBytes = INT32_MIN, U16 alignment = 1) {
        UPtr curr = offset(offsetBytes);
        UPtr aligned = align(curr, alignment);
        Type* result = new (reinterpret_cast<void*>(aligned)) Type(t);
        ptr = aligned + sizeof(Type);
        return result;
    }

    UPtr offset(I32 offsetBytes) {
        if (offsetBytes == INT32_MIN) return ptr;
        ptr += offsetBytes;
        return ptr;
    }

    UPtr raw() { return ptr; }

private:
    UPtr ptr;
};

class SequentialBufferReader {
public:
    explicit SequentialBufferReader(UPtr baseAddress) 
        : m_current(baseAddress), m_bytesRead(0ull) {}

    template <typename T>
    T* consume(size_t count = 1, i32 offsetBytes = INT32_MIN, u16 alignment = 1u) 
    {
        UPtr curr = offset(offsetBytes);
        UPtr aligned = align(curr, alignment);
        T* result = reinterpret_cast<T*>(aligned);
        m_bytesRead += (aligned + sizeof(T) * count) - m_current;
        m_current = aligned + sizeof(T) * count;
        return result;
    }

    UPtr offset(i32 bytes) {
        if (bytes == INT32_MIN) return m_current;
        m_current += bytes;
        return m_current;
    }

    U64 bytesRead() const { return m_bytesRead; }

private:
    UPtr m_current;
    U64 m_bytesRead;
};

R_OS_CALL RecluseFramework_PUBLIC_API std::wstring asciiToWide(const std::string& str); 


namespace GlobalCommands {
namespace Internal {
    // DataListener is an observer of a pointer to a data variable. Usually intended for 
    // command list modification and reading, it can be used to reach out to modify 
    // variables outside of it's module across other areas.
    struct DataListener
    {
        void* value;
        RecluseFramework_PUBLIC_API             DataListener(const std::string& command, void* globalVariable);
    private:
        void                                    storeData(const std::string& command, DataListener* data);
    };
    RecluseFramework_PUBLIC_API DataListener*   obtainData(const std::string& command);
    RecluseFramework_PUBLIC_API Bool            setData(const std::string& command, const void* value, size_t sizeBytesToWrite);
    RecluseFramework_PUBLIC_API Bool            setDataAsString(const std::string& command, const char* value);
} // Internal


// Obtain the value of the global command.
template<typename Class>
Class obtainValue(const std::string& command)
{
    Internal::DataListener* pData = Internal::obtainData(command);
    return pData ? *reinterpret_cast<Class*>(pData->value) : Class();
}

namespace {
// Set the value of the global command.
template<typename Class>
Bool setValue(const std::string& command, Class value)
{
    return Internal::setData(command, &value, sizeof(Class));
}

template<>
Bool setValue(const std::string& command, std::string value)
{
    return Internal::setDataAsString(command, value.c_str());
}

template<>
Bool setValue(const std::string& command, const char* value)
{
    return Internal::setDataAsString(command, value);
}
} // anonymous namespace

#if defined(RECLUSE_DEVELOPER) || defined(RECLUSE_DEBUG)
#define R_DECLARE_GLOBAL_VARIABLE(varName, defaultValue, commandName, dataType) \
    dataType varName = defaultValue; \
    Recluse::GlobalCommands::Internal::DataListener _listener__ ## varName = Recluse::GlobalCommands::Internal::DataListener(commandName, &varName);
#else
#define R_DECLARE_GLOBAL_VARIABLE(varName, defaultValue, commandName, dataType) \
    dataType varName = defaultValue;
#endif

#define R_DECLARE_GLOBAL_BOOLEAN(varName, defaultValue, commandName) R_DECLARE_GLOBAL_VARIABLE(varName, defaultValue, commandName, Recluse::Bool)
#define R_DECLARE_GLOBAL_F32(varName, defaultValue, commandName) R_DECLARE_GLOBAL_VARIABLE(varName, defaultValue, commandName, Recluse::F32)
#define R_DELCARE_GLOBAL_I32(varName, defaultValue, commandName) R_DECLARE_GLOBAL_VARIABLE(varName, defaultValue, commandName, Recluse::I32)
#define R_DECLARE_GLOBAL_U32(varName, defaultValue, commandName) R_DECLARE_GLOBAL_VARIABLE(varName, defaultValue, commandName, Recluse::U32)
#define R_DECLARE_GLOBAL_STRING(varName, defaultValue, commandName) R_DECLARE_GLOBAL_VARIABLE(varName, defaultValue, commandName, std::string)
} // GlobalCommands
} // Recluse
#endif // RECLUSE_UTILITY_HPP