#include "MessageQueueWindows.h"
#include "OSUtilities.h"

#include <iostream>

/*Taken from https://stackoverflow.com/questions/38154985/string-to-lpcwstr-in-c*/

BufferShmServer::BufferShmServer(const char* name, unsigned int size, blocking_queue<queueDT> &q)
    : name_(name)
    , size_(size)
    , eventServerTermination_(nullptr)
    , listenContinue_(true)
    , mOutputBlockingQ(q)
    ,mMessageCounter(0)
{
    if (!init())
    {
        throw std::runtime_error("BufferShmServer constructor init failed.");
    }
    this->listenerStart();
}
blocking_queue<queueDT>& BufferShmServer::getQueueHandle()
{
    return this->mOutputBlockingQ;
}
// Stopping instant or, if on-going buffer write: after buffer write done or latest its timeout.
BufferShmServer::~BufferShmServer()
{
    listenerStop();

    SetEvent(eventServerTermination_);
 

 
    if (eventServerTermination_) CloseHandle(eventServerTermination_);
    if (hPipe) CloseHandle(hPipe);

    eventServerTermination_ = nullptr;
    hPipe = nullptr;
}


void BufferShmServer::listenerStart()
{
    listenerThread_ = std::thread(&BufferShmServer::listenerThread, this);
}

void BufferShmServer::listenerStop()
{
    listenContinue_ = false;

    if (listenerThread_.joinable())
    {
        listenerThread_.join();
    }
}
void BufferShmServer::listenerThread()
{
    BOOL fConnected = false;
    while (listenContinue_)
    {
        std::vector<unsigned char> buffer(size_);

        BOOL fSuccess = FALSE;
        LPDWORD bytesRead = 0;
        DWORD  cbRead = 0;
   
        while (!fConnected)
        {
            fConnected = ConnectNamedPipe(hPipe, NULL) ?
                TRUE : (GetLastError() == ERROR_PIPE_CONNECTED);
        }

        if (!listenContinue_)
            break;
        fSuccess = ReadFile(
            hPipe,        // handle to pipe 
            buffer.data(),    // buffer to receive data 
            DWORD(buffer.size()), // size of buffer 
            &cbRead, // number of bytes read 
            NULL);        // not overlapped I/O 
        /*Handle the error*/
        if (!fSuccess)
        {
            DWORD dwError = GetLastError();
            if((dwError == ERROR_BROKEN_PIPE) ||
                (dwError == ERROR_PIPE_NOT_CONNECTED) ||
                (dwError == ERROR_INVALID_HANDLE))
            {
                DisconnectNamedPipe(hPipe);
                /*We have detected a disconnected*/
                fConnected = FALSE;
                std::cout << "Disconnected from named pipe: " << dwError << std::endl;
            }
        }
        if(fSuccess)
        {
            /*First four bytes are the size (UINT32)*/
            uint32_t BufferSize =(uint32_t)cbRead;
            uint32_t BufferCounter = 0;
            char* tempPtr = (char*)buffer.data();
            /*Create a vector*/
            queueDT buffer = queueDT(tempPtr,tempPtr + BufferSize +32);
            mOutputBlockingQ.push(std::move(buffer));
        }
    }

    // Cleanup
    CloseHandle(hPipe);
    CloseHandle(eventServerTermination_);
    eventServerTermination_ = nullptr;
}
bool BufferShmServer::init()
{
    std::string lpszPipename = "\\\\.\\pipe\\" + name_;
    hPipe = CreateNamedPipe(
        InuCommon::COsUtilities::ConvertEncoding(lpszPipename).c_str(),             // pipe name 
        PIPE_ACCESS_DUPLEX,       // read/write access 
        PIPE_TYPE_MESSAGE |       // message type pipe 
        PIPE_READMODE_MESSAGE |   // message-read mode 
        PIPE_WAIT,                // blocking mode 
        PIPE_UNLIMITED_INSTANCES, // max. instances  
        size_,                  // output buffer size 
        size_,                  // input buffer size 
        10*1000,                        // client time-out 
        NULL);                    // default security attribute 
    if (hPipe == INVALID_HANDLE_VALUE)
    {
        std::cout << "Failed to create named pipe " << std::endl;
        return false;
    }

    eventServerTermination_ = CreateEvent(NULL, FALSE, FALSE, InuCommon::COsUtilities::ConvertEncoding(name_ + "EventServerTermination").c_str());
    if (eventServerTermination_ == nullptr)
    {
        std::cerr << "Error creating event signal for server termination" << std::endl;
        return false;
    }


    return true;
}


BufferShmClient::BufferShmClient(const char* name, unsigned int size)
        : name_(name)
    , size_(size)
    , mMessageCounter(0)

{
    std::string lpszPipename = "\\\\.\\pipe\\" + name_;
    hPipe   = CreateFile(
        InuCommon::COsUtilities::ConvertEncoding(lpszPipename).c_str(),   // pipe name 
            GENERIC_READ |  // read and write access 
            GENERIC_WRITE,
            0,              // no sharing 
            NULL,           // default security attributes
            OPEN_EXISTING,  // opens existing pipe 
            0,              // default attributes 
            NULL);          // no template file 
    if (hPipe == INVALID_HANDLE_VALUE)
       std::cout << "Couldn't find named pipe with name " << lpszPipename << std::endl;

    this->hcloseClientH = OpenEvent(EVENT_ALL_ACCESS, FALSE, InuCommon::COsUtilities::ConvertEncoding(name_ + "EventServerTermination").c_str());
    if (hcloseClientH == nullptr)
    {
        std::cerr << "Error opening event signal for server termination." << std::endl;
        CloseHandle(hPipe);
        return;
    }

    // The pipe connected; change to message-read mode. 

    DWORD   dwMode = PIPE_READMODE_MESSAGE;
    BOOL fSuccess = SetNamedPipeHandleState(
        hPipe,    // pipe handle 
        &dwMode,  // new pipe mode 
        NULL,     // don't set maximum bytes 
        NULL);    // don't set maximum time 
    if (!fSuccess)
    {
        std::cout << "Couldn't set pipe to read mode " << std::endl;
    }

}

BufferShmClient::~BufferShmClient()
{
    FlushFileBuffers(hPipe);
    DisconnectNamedPipe(hPipe);
    CloseHandle(hPipe);
}

#include <assert.h>
// blocks until possible to write and writing done. Timeout basically to unblock this.
void BufferShmClient::write(unsigned char* data, unsigned int size)
{
    std::unique_lock<std::mutex> lock(mMutex);
    LPDWORD bytesWritten = 0;
    BOOL fSuccess = WriteFile(
        hPipe,                  // pipe handle 
        data,             // message 
        size,              // message length 
        bytesWritten,             // bytes written 
        NULL);                  // not overlapped 

    if (!fSuccess)
    {
        std::cout << "Couldn't write to pipe " << std::endl;
    }
}


   



