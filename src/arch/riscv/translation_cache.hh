/*
 * Copyright (c) 2026 University of Siena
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

#ifndef __RISCV_TRANSLATION_CACHE__
#define __RISCV_TRANSLATION_CACHE__

#include <unordered_map>
#include <list>
#include <vector>
#include <iostream>

#include "base/types.hh"
#include "arch/riscv/pagetable.hh"

namespace gem5 {

namespace RiscvISA {

class CacheLRU
{
private:
    uint64_t size;
    std::list<Addr> tags;
    std::unordered_map<Addr, PTESv57> data;
    std::unordered_map<Addr, std::list<Addr>::iterator> lruManager;

public:
    CacheLRU(const uint64_t size_) : size(size_) { assert(size); }

    // Return true if it hits, false if it misses
    bool lookup(const Addr tag, PTESv57 &pte) {
        bool hit; 
        if (lruManager.find(tag) == lruManager.end()) {
            hit = false;
            if (tags.size() == size) {
                // Cache is full. Evict LRU
                Addr last = tags.back();
                tags.pop_back();
                lruManager.erase(last);
                data.erase(last);
            }
        } else {
            hit = true;
            tags.erase(lruManager[tag]);
            pte = data[tag];
            // Update references
            tags.push_front(tag);
            lruManager[tag] = tags.begin();
        }
        return hit;
    }

    void insert(const Addr tag, PTESv57 pte_new) {
        PTESv57 pte_old;
        const bool hit = lookup(tag, pte_old);

        if (!hit) {
            // Insert pte and update reference
            tags.push_front(tag);
            lruManager[tag] = tags.begin();
            data[tag] = pte_new;
        }

        assert(lookup(tag, pte_old));  
    }

    void print() {
        std::cerr << "Partial address\tPTE\tPPN\n";
        for (auto tag : tags) {
            std::cerr << std::hex;
            std::cerr << "0x" << tag << "\t0x" << data[tag] << "\t" << data[tag].ppn << std::endl;
            std::cerr << std::dec;
        }
    }
};


class TranslationCache
{
private:
    struct 
    {
        const uint32_t ipn1 = 18;
        const uint32_t ipn0 = 18;
        const uint32_t offset =12;
    } vAddr2Level;

    Addr pageShift;

    // Split Translation Caches
    CacheLRU* L1_entries;

    uint64_t get_mask(const uint64_t len) { return (1 << len) - 1; }

public:
    TranslationCache() = delete;
    TranslationCache(const uint64_t size_, const Addr pageShift_) :
        pageShift(pageShift_),
        L1_entries{new CacheLRU(size_)}
    {}

    // Return true if hits, false if misses
    bool lookup(Addr vaddr, PTESv57 &pte, uint32_t &memAccesses) {
        // Check if pageSfhift is valid
        assert(pageShift);

        // Split caches lookup
        const Addr l1_search_path = 
            vaddr >> (vAddr2Level.offset + vAddr2Level.ipn0);
        
        if (L1_entries->lookup(l1_search_path, pte)) {
            memAccesses = 1;
            return true;
        }

        memAccesses = 2;
        return false;
    }

    void insert(Addr vaddr, uint32_t pw_level, PTESv57 pte) {
        if (pw_level == 1) {
            const Addr vaddrFields = vaddr >> 
                (vAddr2Level.offset + vAddr2Level.ipn0);
            L1_entries->insert(vaddrFields, pte);
            return;
        }
        fatal("Invalid level during transaltion cache insert\n");
    }

    void print() {
        std::cerr << "--------------------------\n";
        std::cerr << "L1 entries\n";
        L1_entries->print();
    }
};

}   // namespace RiscvISA
}   // namespace gem5

#endif  //__TRANSLATION_CACHE__