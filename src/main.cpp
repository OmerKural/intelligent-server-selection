#include <iostream>
#include <sys/socket.h>


int main()
{
    int res = system("./src/ping_server.sh 10 \"google.com\" ");
    std::cout << res << '\n';
    return 0;
}


