#include "fail.h"

static int live = 0;

struct B {
    ~B() {}
};

struct S : _CD {
    B b;
    const char *name;
    S( const char *s ) : name( s ) {
        if( s[0] == '!' ) {
            throw 1;
        }
        ++live;
    }
    ~S() {
        --live;
    }
};

struct A {
    S s1;
    S s2;
};

struct Outer {
    int pad;
    A a;
    S s3;
};

struct Single {
    S s;
};

int main() {
    {
        Single test = { "hello" };
        if( live != 1 ) _fail;
        (void)test;
    }
    if( live != 0 ) _fail;

    bool caught = false;
    try {
        A test = { "a", "!b" };
        (void)test;
    } catch( int ) {
        caught = true;
    }
    if( !caught || live != 0 ) _fail;

    caught = false;
    try {
        Outer test = { 1, { "a", "b" }, "!c" };
        (void)test;
    } catch( int ) {
        caught = true;
    }
    if( !caught || live != 0 ) _fail;

    caught = false;
    try {
        A arr[2] = { { "a", "b" }, { "c", "!d" } };
        (void)arr;
    } catch( int ) {
        caught = true;
    }
    if( !caught || live != 0 ) _fail;

    try {
        static A st = { "s1", "s2" };
        (void)st;
    } catch( ... ) {
        _fail;
    }
    if( live != 2 ) _fail;

    _PASS;
}
