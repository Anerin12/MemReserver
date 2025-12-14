#include <new>
#include <stdexcept>
#include <type_traits>

struct NotEnoughSlotsError : public std::runtime_error
{
    size_t count;
    NotEnoughSlotsError(size_t c) : std::runtime_error("Not enough slots. Count: " + std::to_string(c)), count(c) {}
};

struct EmptySlotError : public std::runtime_error
{
    EmptySlotError() : std::runtime_error("Slot is empty") {}
};

struct ObjectNotFoundError : public std::runtime_error
{
    ObjectNotFoundError() : std::runtime_error("Object not found in storage") {}
};

template <typename T, size_t N>
class MemReserver
{
private:
    alignas(T) char buffer_[N * sizeof(T)];
    bool used_[N];
    size_t count_ = 0;

public:
    MemReserver()
    {
        for (size_t i = 0; i < N; ++i)
        {
            used_[i] = false;
        }
    }

    ~MemReserver()
    {
        clear();
    }

    template <typename... Args>
    T &create(Args &&...args)
    {
        size_t index = find_free_slot();
        if (index == N)
        {
            throw NotEnoughSlotsError(count_);
        }

        T *ptr = new (&buffer_[index * sizeof(T)]) T(std::forward<Args>(args)...);
        used_[index] = true;
        ++count_;
        return *ptr;
    }

    void remove(size_t index)
    {
        if (index >= N || !used_[index])
        {
            throw EmptySlotError();
        }

        T *ptr = reinterpret_cast<T *>(&buffer_[index * sizeof(T)]);
        ptr->~T();
        used_[index] = false;
        --count_;
    }

    size_t get_count() const
    {
        return count_;
    }

    T &get(size_t index)
    {
        if (index >= N || !used_[index])
        {
            throw EmptySlotError();
        }
        return *reinterpret_cast<T *>(&buffer_[index * sizeof(T)]);
    }

    size_t position(const T &obj) const
    {
        for (size_t i = 0; i < N; ++i)
        {
            if (used_[i])
            {
                const T *ptr = reinterpret_cast<const T *>(&buffer_[i * sizeof(T)]);
                if (ptr == &obj)
                {
                    return i;
                }
            }
        }
        throw ObjectNotFoundError();
    }

private:
    size_t find_free_slot() const
    {
        for (size_t i = 0; i < N; ++i)
        {
            if (!used_[i])
            {
                return i;
            }
        }
        return N; 
    }

    void clear()
    {
        for (size_t i = 0; i < N; ++i)
        {
            if (used_[i])
            {
                T *ptr = reinterpret_cast<T *>(&buffer_[i * sizeof(T)]);
                ptr->~T();
                used_[i] = false;
            }
        }
        count_ = 0;
    }
};

#include <iostream>

struct SomeClass
{
    int a, b, c;
    SomeClass() : a(0), b(0), c(0) {}
    SomeClass(int a, int b, int c) : a(a), b(b), c(c) {}
    void print() const
    {
        std::cout << "SomeClass(" << a << ", " << b << ", " << c << ")\n";
    }
};

int main()
{
    MemReserver<SomeClass, 2> reserver;

    auto &obj1 = reserver.create();
    auto &obj2 = reserver.create(1, 2, 3);

    try
    {
        reserver.create(); // вызывает исключение
    }
    catch (const NotEnoughSlotsError &e)
    {
        std::cout << e.what() << std::endl;
    }

    std::cout << "Position of obj1: " << reserver.position(obj1) << std::endl;
    reserver.remove(reserver.position(obj1));

    try
    {
        auto &obj3 = reserver.get(0); // вызывает исключение, т.к. слот пуст
    }
    catch (const EmptySlotError &e)
    {
        std::cout << e.what() << std::endl;
    }

    return 0;
}