#ifndef BUFFERSHM
#define BUFFERSHM

#include "simple_blocking_queue.h"

#include <windows.h>
#include <mutex>

typedef void (*BufferAfterWriteCallbackFunction)(char*, unsigned int);
typedef  std::vector<unsigned char> queueDT;

class BufferShmServer
{
public:
    BufferShmServer(const char* name, unsigned int size, blocking_queue<queueDT> &q);
    ~BufferShmServer();


    void listenerThread();
    blocking_queue<queueDT>& getQueueHandle();
    void listenerStart();

private:

    void listenerStop();
    bool init();
    std::string name_;
    unsigned int size_;
    HANDLE eventServerTermination_;
    bool listenContinue_;
    std::thread listenerThread_;
    uint32_t mMessageCounter = 0;
    blocking_queue<queueDT> &mOutputBlockingQ; /* https://morestina.net/blog/1400/minimalistic-blocking-bounded-queue-for-c*/

    HANDLE hPipe;
};

class BufferShmClient
{
public:
    BufferShmClient(const char* name, unsigned int size);
    void write(unsigned char* data, unsigned int size);
    void unsafeRead(char* target, unsigned int size);
    ~BufferShmClient();
    bool init();


private:

    std::string name_;
    unsigned int size_;

    uint32_t mMessageCounter = 0;
    std::mutex(mMutex);

    HANDLE hPipe;
    HANDLE hcloseClientH;


};

#endif
