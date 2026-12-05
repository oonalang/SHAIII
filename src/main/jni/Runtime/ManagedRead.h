#pragma once
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <string>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <unistd.h>

namespace managed_read {
using Address=std::uintptr_t;
struct CopyChannel {
    int descriptors[2]{-1,-1};
    void Reset() noexcept {
        for(auto& descriptor:descriptors) {if(descriptor>=0) close(descriptor);descriptor=-1;}
    }
    ~CopyChannel() {Reset();}
    bool Copy(Address source,void* destination,std::size_t size) noexcept {
        if(size>4096) return false;
        if(descriptors[0]<0 && pipe2(descriptors,O_CLOEXEC|O_NONBLOCK)!=0) return false;
        ssize_t sent;
        do {sent=syscall(SYS_write,descriptors[1],reinterpret_cast<void*>(source),size);} while(sent<0 && errno==EINTR);
        if(sent!=static_cast<ssize_t>(size)) {Reset();return false;}
        ssize_t received;
        do {received=syscall(SYS_read,descriptors[0],destination,size);} while(received<0 && errno==EINTR);
        if(received!=static_cast<ssize_t>(size)) {Reset();return false;}
        return true;
    }
};
inline bool Copy(Address source,void* destination,std::size_t size) noexcept {
    if(!source || !destination || !size || size>static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()) ||
        size-1>std::numeric_limits<Address>::max()-source) return false;
    thread_local bool useChannel=false;
    if(!useChannel) {
        iovec local{destination,size},remote{reinterpret_cast<void*>(source),size};
        ssize_t copied;
        do {copied=syscall(SYS_process_vm_readv,getpid(),&local,1UL,&remote,1UL,0UL);} while(copied<0 && errno==EINTR);
        if(copied==static_cast<ssize_t>(size)) return true;
        if(copied>=0 || (errno!=ENOSYS && errno!=EPERM && errno!=EACCES)) return false;
        useChannel=true;
    }
    thread_local CopyChannel channel;
    return channel.Copy(source,destination,size);
}
template<class T> inline bool Read(Address object,std::size_t offset,T& value) noexcept {
    value={};
    if(!object || offset>std::numeric_limits<Address>::max()-object) return false;
    T copy{};
    if(!Copy(object+offset,&copy,sizeof(copy))) return false;
    value=copy;return true;
}
template<std::size_t Maximum=512> struct ListSnapshot {
    std::array<Address,Maximum> entries{};
    std::size_t count=0;
    bool Capture(Address list) noexcept {
        count=0;
        struct Header {Address klass,monitor,items;std::int32_t count,version;} before{},after{};
        if(!Read(list,0,before) || before.count<0 || static_cast<std::size_t>(before.count)>Maximum) return false;
        if(!before.count) return true;
        std::uint64_t capacity=0;
        const auto bytes=static_cast<std::size_t>(before.count)*sizeof(Address);
        if(!Read(before.items,0x18,capacity) || capacity<static_cast<std::uint64_t>(before.count) || capacity>4096 ||
            before.items>std::numeric_limits<Address>::max()-0x20-bytes) return false;
        for(std::size_t offset=0;offset<bytes;) {
            const auto chunk=std::min<std::size_t>(4096,bytes-offset);
            if(!Copy(before.items+0x20+offset,reinterpret_cast<unsigned char*>(entries.data())+offset,chunk)) return false;
            offset+=chunk;
        }
        if(!Read(list,0,after) || before.items!=after.items || before.count!=after.count || before.version!=after.version) return false;
        count=static_cast<std::size_t>(before.count);return true;
    }
    bool Contains(Address object) const noexcept {
        return object && std::find(entries.begin(),entries.begin()+count,object)!=entries.begin()+count;
    }
};
inline std::u16string String16(Address object) {
    std::int32_t length=0;
    if(!Read(object,0x10,length) || length<0 || length>1024 || object>std::numeric_limits<Address>::max()-0x14) return {};
    std::u16string result(static_cast<std::size_t>(length),u'\0');
    if(length && !Copy(object+0x14,result.data(),result.size()*sizeof(char16_t))) return {};
    return result;
}
template<class Emit> inline void Codepoints(const std::u16string& input,Emit emit) {
    for(std::size_t i=0;i<input.size();++i) {
        std::uint32_t code=input[i];
        if(code>=0xd800 && code<=0xdbff) {
            if(i+1<input.size() && input[i+1]>=0xdc00 && input[i+1]<=0xdfff)
                code=0x10000+((code-0xd800)<<10)+(input[++i]-0xdc00);
            else code=0xfffd;
        } else if(code>=0xdc00 && code<=0xdfff) code=0xfffd;
        emit(code);
    }
}
inline std::string Utf8(const std::u16string& input) {
    std::string result;
    result.reserve(input.size());
    Codepoints(input,[&](std::uint32_t code) {
        if(code<0x80) result.push_back(static_cast<char>(code));
        else if(code<0x800) {
            result.push_back(static_cast<char>(0xc0|(code>>6)));
            result.push_back(static_cast<char>(0x80|(code&0x3f)));
        } else if(code<0x10000) {
            result.push_back(static_cast<char>(0xe0|(code>>12)));
            result.push_back(static_cast<char>(0x80|((code>>6)&0x3f)));
            result.push_back(static_cast<char>(0x80|(code&0x3f)));
        } else {
            result.push_back(static_cast<char>(0xf0|(code>>18)));
            result.push_back(static_cast<char>(0x80|((code>>12)&0x3f)));
            result.push_back(static_cast<char>(0x80|((code>>6)&0x3f)));
            result.push_back(static_cast<char>(0x80|(code&0x3f)));
        }
    });
    return result;
}
inline std::string String(Address object) {return Utf8(String16(object));}
}
