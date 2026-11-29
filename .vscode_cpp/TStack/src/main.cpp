#include<iostream>
#include"stack.h"
int main()
{
    int n = 10;
    using namespace std;
    Stack<int> s;
    s.push(n);
    s.showtop();
    int m = 4;
    int num = 0;
    num = m + s[0];
    // s +m;
    // s + m;
    s.showtop();
    cout<<s<<endl;
    Stack<int> z(s);
    cout<<s<<"\n";
    cout<<z<<endl;
    return 0;
}
