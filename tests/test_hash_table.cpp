#include "storage/hash_table.h"
#include <iostream>
#include <cassert>

using namespace cache;

void testHashTableBasic() {
    std::cout << "Test: HashTable basic operations" << std::endl;
    
    HashTable ht(4, 16);
    
    // Test set and get
    assert(ht.set("key1", "value1") == true);
    std::string value;
    assert(ht.get("key1", value) == true);
    assert(value == "value1");
    
    // Test update
    assert(ht.set("key1", "value1_updated") == true);
    assert(ht.get("key1", value) == true);
    assert(value == "value1_updated");
    
    // Test delete
    assert(ht.del("key1") == true);
    assert(ht.get("key1", value) == false);
    
    // Test exists
    assert(ht.exists("key1") == false);
    assert(ht.set("key2", "value2") == true);
    assert(ht.exists("key2") == true);
    
    std::cout << "  PASSED" << std::endl;
}

void testHashTableExpire() {
    std::cout << "Test: HashTable expire" << std::endl;
    
    HashTable ht(4, 16);
    
    // Set with expire time
    int64_t expire_time = Utils::getCurrentTimeMillis() + 1000;  // 1 second later
    assert(ht.set("key1", "value1", expire_time) == true);
    
    // Should still be able to get before expire
    std::string value;
    assert(ht.get("key1", value) == true);
    
    // Check TTL
    int64_t ttl = ht.getExpire("key1");
    assert(ttl > 0);
    
    std::cout << "  PASSED" << std::endl;
}

void testHashTableSize() {
    std::cout << "Test: HashTable size" << std::endl;
    
    HashTable ht(4, 16);
    
    assert(ht.size() == 0);
    
    ht.set("key1", "value1");
    assert(ht.size() == 1);
    
    ht.set("key2", "value2");
    assert(ht.size() == 2);
    
    ht.del("key1");
    assert(ht.size() == 1);
    
    ht.clear();
    assert(ht.size() == 0);
    
    std::cout << "  PASSED" << std::endl;
}

int main() {
    std::cout << "=== HashTable Tests ===" << std::endl;
    
    testHashTableBasic();
    testHashTableExpire();
    testHashTableSize();
    
    std::cout << "All tests passed!" << std::endl;
    
    return 0;
}
