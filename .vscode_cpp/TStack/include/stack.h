#pragma once
#include<iostream>
using std::cout;
using std::ostream;
using std::endl;
template <class T>
class Stack//top为1-stacksize,items[i] == items[items+1]
{//top是元素数，不是最大下标
    enum{SIZE = 50};
    int stacksize;
    T* items;
    int top;
    public:
    //Stack(int stacksize = SIZE);
    explicit Stack(int stacksize = SIZE);
    //防止Stack s = 10被隐式生成，要求正确写为Stack s = s(10);
    ~Stack();
    Stack(const Stack&);
    bool isfull()const;
    bool isempty()const;
    bool push(const T&);
    bool pop(T&);
    //template<typename U>
    //Stack<T>& operator=(const Stack<U>&);
    //非模板，类内无需以模板函数形式写
    //特殊重置赋值运算符不能采用模板类
    Stack& operator=(const Stack&);
    template<typename U>
    Stack& operator=(const Stack<U>& s);
    Stack& operator+=(const Stack& t);
    template<typename U>
    friend ostream& operator<<(ostream& os,const Stack<U>& stack);
    T& operator[](int i);
    const T& operator[](int i)const;
    // 类内
// template<typename U>
// friend Stack<U> operator+(const Stack<U>& s1, const Stack<U>& s2);
    friend Stack& operator+(const Stack& s1,const Stack& s2)
{//非模板友元函数，只能写在类内,或者转换为模板
    int size = max(SIZE,s1.top+s2.top);
    Stack s3(size);
    s3.top = s1.top + s2.top;
    for(int i = 0;i<s1.top)
    s3.items[i] = s1.items[i];
    for(int i = 0;i<s2.top;i++)
    s3.items[s1.top+i] = s2.items[i];
    return s3;//但不能返回临时变量的引用
}
    void showtop()const;
    int gettop()const;
    explicit operator int()const;
};
// template<typename T>
// Stack<T> operator+(const Stack<T>& s1, const Stack<T>& s2)
// {
//     int cap = s1.top + s2.top;          // 不用 SIZE，也不用 max
//     Stack<T> s3(cap);                   // 必须写 Stack<T>，CTAD 推不出 T
//     for (int i = 0; i < s1.top; ++i)
//         s3.items[i] = s1.items[i];
//     for (int i = 0; i < s2.top; ++i)
//         s3.items[s1.top + i] = s2.items[i];
//     s3.top = s1.top + s2.top;
//     return s3;                          // 返回值，不能返回局部引用
// }
template<typename T>
int Stack<T>::gettop()const
{
    return top;
}
template<typename T>
Stack<T> operator+(const Stack<T>& s1,const Stack<T>& s2)
{
    int size = max(SIZE,s1.top+s2.top);
    Stack s3(size);
    s3.top = s1.top + s2.top;
    for(int i = 0;i<s1.top)
    s3.items[i] = s1.items[i];
    for(int i = 0;i<s2.top;i++)
    s3.items[s1.top+i] = s2.items[i];
    return s3;//但不能返回临时变量的引用
}
template<typename T>
Stack<T>:: operator int()const
{
    return top;
}
template<typename T>
Stack<T>::Stack(int size)
:stacksize(size),items((stacksize !=0)?new T[stacksize]:nullptr),top(0){}
template<typename T>
Stack<T>::~Stack()
{
    delete[]items;
}
template<typename T>
Stack<T>::Stack(const Stack& s)
{
    if(s.stacksize == 0)
    {
        stacksize = 0;
        top = 0;
        items = nullptr;
        return;
    }
    stacksize = s.stacksize;
    top = s.top;
    items = new T[stacksize];
    for(int i = 0;i<top;i++)
    //*items[i] = *s.items[i];//栈不需要深拷贝，栈只负责存储
    items[i] = s.items[i];//栈不负责存储数据的安全性，双重释放不是栈的工作
}
template<typename T>
bool Stack<T>::isfull()const
{
    if(top == stacksize)
    return true;
    return false;
}
template<typename T>
bool Stack<T>::isempty()const
{
    if(top == 0)
    return true;
    return false;
}
template<typename T>
bool Stack<T>::push(const T& t)
{
    if(isfull())
    return false;
    items[top++] = t;
    return true;
}
template<typename T>
void Stack<T>::showtop()const
{
    cout<<"栈总存储数据数量为"<<top<<endl;
}
template<typename T>
bool Stack<T>::pop(T& t)
{
    if(isempty())
    return false;
    t = items[--top];//top是元素数，是下一个元素的坐标，不是这一个元素的坐标
    return true;
}
template<typename T>
T& Stack<T>::operator[](int i)
{
    // if(i>top)//暂时无法处理该异常
    //     return;
    return items[i];
}
template<typename T>
const T& Stack<T>::operator[](int i)const
{
    // if(i>top)
    //     return;
    return items[i];
}//错误
// template<typename T>
// template<typename U>
// Stack<T>& Stack<T>::operator=(const Stack<U>& s)
// {
//     if(&s == this)
//         return *this;
//     if(items != nullptr)
//         delete[]items;
//     sizestack = s.sizestack;
//     items = new T[sizestack];
//     top = s.top;
//     for(int i = 0;i<top;i++)
//         items[i] = s.items[i];
//     return *this;
// }
template<typename T>
Stack<T>& Stack<T>::operator=(const Stack& s)
{//针对同类
    if(this == &s)
    return *this;
    delete[] items;
    items = nullptr;
    stacksize = s.stacksize;
    items = new T[stacksize];
    top = s.top;
    for(int i = 0;i<top;i++)
    items[i] = s.items[i];
    return *this;
}//未写对
// template<typename T>
// template<typename U>
// Stack<T>& Stack<T>::operator=(const Stack<U>& s)
// {
//     delete[] items;
//     stacksize = s.stacksize;
//     top = s.top;
//     items = new T[stacksize];
//     for(int i = 0;i<top;i++)
//         items[i] = s.items[i];
//     return *this;
// }
template<typename T>
Stack<T>& Stack<T>::operator+=(const Stack& t)
{
    if(top+t.top>stacksize)
    {
        cout<<"out of stacksize,false\n";
        return *this;
    }
    for(int i = 0;i<t.top;i++)
    items[top+i] = t.items[i];
    top += t.top;
    return *this;
}
template<typename U>//友元函数无权限直接访问类内成员，必须借助引用引入的s
ostream& operator<<(ostream& os,const Stack<U>& s)
{//const 引用只能调用const函数，如果非const,无法调用
    if(s.isempty())
    {
        os<<"Stack is empty\n";
        return os;
    }
    for(int i = 0;i<s.top;i++)
    {
        os<<s.items[i]<<" ";
        if(i%5 == 4)
        os<<endl;
   }
    return os;
}
