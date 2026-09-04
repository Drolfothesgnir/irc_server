INC_DIRS += -Imodules/tcp/modules/stream_distributor/modules/address_queue/include

MODULE_SRCS += modules/tcp/modules/stream_distributor/modules/address_queue/src/addr_q_lifecycle.c \
	       modules/tcp/modules/stream_distributor/modules/address_queue/src/addr_q_ops.c 
MODULE_OBJS := $(MODULE_SRCS:.c=.o)

ADDR_Q_TEST_SRCS := modules/tcp/modules/stream_distributor/modules/address_queue/tests/main.c \
		    modules/tcp/modules/stream_distributor/modules/address_queue/tests/addr_q_lifecycle_test.c \
		    modules/tcp/modules/stream_distributor/modules/address_queue/tests/addr_q_ops_test.c \
		    modules/tcp/modules/stream_distributor/modules/address_queue/tests/mock_alloc.c

ADDR_Q_TEST_OBJS := $(ADDR_Q_TEST_SRCS:.c=.o)

test_addr_q.out: $(ADDR_Q_TEST_OBJS) $(MODULE_OBJS)
	$(CC) $^ $(LDFLAGS) -Wl,--wrap=malloc -Wl,--wrap=realloc -o $@

TEST_BINS += test_addr_q.out

-include $(ADDR_Q_TEST_SRCS:.c=.d)
