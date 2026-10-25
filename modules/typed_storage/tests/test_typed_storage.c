#include <assert.h>

#include "typed_storage.h"

DECLARE_TYPED_STORAGE(IntStorage, int)
DEFINE_TYPED_STORAGE(IntStorage, int)

int main(void)
{
    IntStorage storage;

    assert(IntStorage_init(&storage, 2, 10) == STORAGE_OK);

    assert(storage.capacity == 2);

    IntStorage_destroy(&storage);

    return 0;
}
