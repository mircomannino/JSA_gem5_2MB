/*
* Copyright (c) 2023 University of Siena
* All rights reserved.
*
* Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions are
* met: redistributions of source code must retain the above copyright
* notice, this list of conditions and the following disclaimer;
* redistributions in binary form must reproduce the above copyright
* notice, this list of conditions and the following disclaimer in the
* documentation and/or other materials provided with the distribution;
* neither the name of the copyright holders nor the names of its
* contributors may be used to endorse or promote products derived from
* this software without specific prior written permission.
*
* THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
* "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
* LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
* A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
* OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
* LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
* DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
* THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
* (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
* OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
* author: Mirco Mannino
*/

#ifndef __IAS_CACHE_LRU_OLD__
#define __IAS_CACHE_LRU_OLD__

#include <unordered_map>
#include <list>

#include "base/types.hh"

namespace gem5 {

typedef struct {
    Addr ppn;
    bool leaf;
    bool shared;
    bool valid;
} PTE;

class IASCacheLRU
{
private:
    uint64_t size;
    std::list<Addr> tags;
    std::unordered_map<Addr, Addr> data;
    std::unordered_map<Addr, std::list<Addr>::iterator> lruManager;

public:
    IASCacheLRU(const uint64_t size_) : size(size_) { assert(size); }

    // Return true if it hits, false if it misses
    bool lookup(const Addr tag, Addr &out_data, bool doInsert=false) {
        bool hit; 
        if (lruManager.find(tag) == lruManager.end()) {
            hit = false;
            if (tags.size() == size && doInsert) {
                // Cache is full. Evict LRU
                Addr last = tags.back();
                tags.pop_back();
                lruManager.erase(last);
                data.erase(last);
            }
        } else {
            hit = true;
            tags.erase(lruManager[tag]);
            out_data = data[tag];
            // Update references
            tags.push_front(tag);
            lruManager[tag] = tags.begin();
        }

        if (!hit && doInsert) {
            Addr noData = 0x0;
            insert(tag, noData);
        }

        return hit;
    }

    // Lookup without returning data value
    bool lookup(const Addr tag, bool doInsert=false) {
        Addr noData = 0x0;
        return lookup(tag, noData, doInsert);
    }

    void insert(const Addr tag, Addr new_data) {
        Addr old_data;
        const bool hit = lookup(tag, old_data, false);

        if (hit) {
            assert(new_data == old_data);
        } else {
            // Insert new data and update reference
            tags.push_front(tag);
            lruManager[tag] = tags.begin();
            data[tag] = new_data;
        }

        assert(lookup(tag, old_data));  
    }

    void print() {
        std::cerr << "Tag\tdata\n";
        for (auto tag : tags) {
            std::cerr << std::hex;
            std::cerr << "0x" << tag << "\t0x" << data[tag] << std::endl;
            std::cerr << std::dec;
        }
    }
};

}

#endif  //__IAS_CACHE_LRU_OLD__