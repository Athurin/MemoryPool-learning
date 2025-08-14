# 前言

什么是内存池？什么是 C++ 的 allocator？

内存池简单说，是为了**减少频繁使用 malloc/free new/delete 等系统调用而造成的性能（时间、空间）损耗**而设计的。在 C/C++中，通常使用 `malloc` 或 `new` 进行动态内存管理。这些函数相当慢，并且附带一些内存开销。如果你只做几次调用并请求大块内存，这没什么问题，但如果需要存储许多小对象，时间和内存开销对高性能程序来说可能无法接受。这时就需要内存池。内存池以大块方式分配内存，并将内存分割成更小的片段。每次请求内存时，会返回其中一个小的片段，而不是调用操作系统或堆分配器。只有当你事先知道对象的大小，才能使用内存池，但如果你知道了，内存池有很多优势：

* 它比 `malloc` 或 `new` 快得多
* 由于每个对象的大小事先已知，因此几乎没有内存开销（即无需存储分配元数据）
* 几乎没有内存碎片
* 不需要逐个释放对象。分配器会在其析构函数被调用时释放所有已分配的内存。请注意，这仅适用于对象具有默认析构函数的情况。

缺点：

* 对象具有固定的大小，这必须事先知道。
* 可能需要根据具体应用进行微调。使用模板类可以非常容易地实现这一点。

**当需要分配许多相同大小的对象时，应该使用内存池**。这通常在你实现常见数据结构，如链表、二叉搜索树、带链的哈希表等时是这种情况。在这些情况下使用内存池可以显著提高性能并大幅减少内存浪费。

**C/C++兼容性：**

MemoryPool 大部分符合 C++ 标准库的分配器。这意味着你可以使用它与 `allocator_traits` （[参见此处]（http://www.cplusplus.com/reference/memory/allocator_traits/））或就像你使用 `std::allocator` （[参见此处]（http://www.cplusplus.com/reference/memory/allocator/））一样。不过存在一些差异：

* MemorPool 不能通过一次 `allocate` 调用分配多个对象，并且会简单地忽略你传递给 allocate/deallocate 函数的计数值。修复这个问题并不太难，但它会降低性能并导致内存碎片化。
* 这不是线程安全的。应该为每个线程创建一个不同的实例（建议）或者找到某种方式来调度对分配器的查询。

那么，allocator 呢？它默默的工作在 C++ 所有容器的内存分配上。

* [http://www.cnblogs.com/wpcockroach/archive/2012/05/10/2493564.html](http://www.cnblogs.com/wpcockroach/archive/2012/05/10/2493564.html)
* [http://blog.csdn.net/justaipanda/article/details/7790355](http://blog.csdn.net/justaipanda/article/details/7790355)
* [http://www.cplusplus.com/reference/memory/allocator/](http://www.cplusplus.com/reference/memory/allocator/)
* [http://www.cplusplus.com/reference/memory/allocator_traits/](http://www.cplusplus.com/reference/memory/allocator_traits/)

这样一个 memory pool allocator 可以与大多数 STL 容器兼容，也可以应用于你自定义的类。像作者给出的例子 —— test.cpp， 是用一个基于自己写的 stack 来做 memory pool allocator 和 new/delete 性能的对比 —— 最后当然是 memory pool allocator 更优。

## 项目

Github：[MemoryPool](https://github.com/cacay/MemoryPool)

## 基本使用

因为这是一个 allocator 类，所以所有使用 std::allocator 的地方都可以使用这个 MemoryPool。在项目的 test.cpp 中，MemoryPool 作为 allocator 用于 StackAlloc（作者实现的 demo 类） 的内存管理类。定义如下：

```
StackAlloc<int, MemoryPool<int> > stackPool;
```

其次，你也可以将其直接作为任一类型的内存池，用 newElement 创建新元素，deleteElement 释放元素，就像 new/delete 一样。用下面的例子和 new/delete 做对比：

```c++
#include <iostream>
#include <cassert>
#include <time.h>
#include <vector>
#include <stack>

#include "MemoryPool.h"

using namespace std;

/* Adjust these values depending on how much you trust your computer */
#define ELEMS 1000000
#define REPS 50

int main()
{

    clock_t start;

    MemoryPool<size_t> pool;
    start = clock();
    for(int i = 0;i < REPS;++i)
    {
        for(int j = 0;j< ELEMS;++j)
        {
            // 创建元素
            size_t* x = pool.newElement();

            // 释放元素
            pool.deleteElement(x);
        }
    }
    std::cout << "MemoryPool Time: ";
    std::cout << (((double)clock() - start) / CLOCKS_PER_SEC) << "\n\n";


    start = clock();
    for(int i = 0;i < REPS;++i)
    {
        for(int j = 0;j< ELEMS;++j)
        {
            size_t* x = new size_t;

            delete x;
        }
    }
    std::cout << "new/delete Time: ";
    std::cout << (((double)clock() - start) / CLOCKS_PER_SEC) << "\n\n";

    return 0;

}
```

运行的结果是：

```

```

内存池明显更快。如果是自定义的类的话这个差距应该还会更大一点。

## 代码分析

### 主要成员函数

* allocate    分配一个对象所需的内存空间
* deallocate   释放一个对象的内存（归还给内存池，不是给操作系统）
* construct   在已申请的内存空间上构造对象
* destroy  析构对象
* newElement  从内存池申请一个对象所需空间，并调用对象的构造函数
* deleteElement  析构对象，将内存空间归还给内存池
* allocateBlock  从操作系统申请一整块内存放入内存池

### 前置知识点

**placement new** ：advanceCpp项目当中有相关的例子。

核心思想就是在一块预先分配的内存上构造对象。

**union** ：不同类型共享内存。

### 源码刨析

[code-with-comments/memorypool at master · AngryHacker/code-with-comments --- code-with-comments/memorypool at master · AngryHacker/code-with-comments](https://github.com/AngryHacker/code-with-comments/tree/master/memorypool)

`false_type`、`true_type` [std::integral_constant - cppreference.com](https://en.cppreference.com/w/cpp/types/integral_constant.html)

`false_type`、`true_type`是 `std::integral_constant` 的模板特化








end
