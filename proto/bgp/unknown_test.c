/* BIRD -- BGP unknown attribute handling */

#include "test/birdtest.h"
#include "test/bt-utils.h"

#include "nest/protocol.h"
#include "nest/route.h"
#include "conf/conf.h"
#include "proto/bgp/bgp.h"

static int
t_unknown(void)
{
  struct bgp_config cf = { 0 };
  struct bgp_proto p = { .p.name = "test", .cf = &cf, .as4_session = 1 };
  byte attrs[] = { 0x40, BA_ORIGIN, 1, 0, 0x40, BA_AS_PATH, 0,
		   0x40, BA_NEXT_HOP, 4, 192, 0, 2, 1,
		   0x80, 244, 2, 0x22, 0x33 };

  for (uint flags = 0x40; flags <= 0xc0; flags += 0x40)
  {
    struct bgp_parse_state s = { .proto = &p, .pool = tmp_linpool,
				 .ip_reach_len = 1, .as4_session = 1 };
    attrs[14] = flags;
    ea_list *a = bgp_decode_attrs(&s, attrs, sizeof(attrs));
    bt_assert(!!a == !!(flags & BAF_OPTIONAL));
    if (a)
      bt_assert(!!bgp_find_attr(a, 244) == !!(flags & BAF_TRANSITIVE));
  }

  return 1;
}

int
main(int argc, char *argv[])
{
  bt_init(argc, argv);
  bt_bird_init();
  bt_test_suite(t_unknown, "Unknown BGP attribute flags");
  return bt_exit_value();
}
