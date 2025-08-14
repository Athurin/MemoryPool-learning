#ifndef __MEMORY_POOL_H__
#define __MEMORY_POOL_H__

template<typename T, size_t BlockSize = 4096> //一个块的大小默认是4096
class MemortPool
{
public:
    /* 变量类型 */
    //使用typedef固然好，但是推荐使用using
    //typedef T               value_type;
    //typedef T* pointer;
    //typedef T& reference;
    //typedef const T* const_pointer;
    //typedef const T& const_reference;
    //typedef size_t          size_type;
    //typedef ptrdiff_t       difference_type; //sign int
    //typedef std::false_type propagate_on_container_copy_assignment;
    //typedef std::true_type  propagate_on_container_move_assignment;
    //typedef std::true_type  propagate_on_container_swap; 

    using value_type            = T;
    using pointer               = value_type*;
    using reference             = value_type&;
    using const_pointer         = const value_type*;
    using const_reference       = const value_type&;
    using size_type             = size_t;
    using difference_type       = ptrdiff_t;
    using propagate_on_container_copy_assignment    = std::false_type;
    using propagate_on_container_move_assignment    = std::true_type;
    using propagate_on_container_swap               = std::true_type;
};



#endif // !__MEMORY_POOL_H__
