/* BIRD -- BGP aggregator attribute handling */

#include "test/birdtest.h"
#include "test/bt-utils.h"

#include "nest/protocol.h"
#include "nest/route.h"
#include "nest/attrs.h"
#include "conf/conf.h"
#include "proto/bgp/bgp.h"
#include "lib/unaligned.h"

static void
check_aggregator(int as4, byte *aggr, uint len, u32 expected)
{
  struct bgp_config cf = { 0 };
  struct bgp_proto p = { .p.name = "test", .cf = &cf, .as4_session = as4 };
  struct bgp_parse_state s = { .proto = &p, .pool = tmp_linpool,
			       .ip_reach_len = 1, .as4_session = as4 };
  byte attrs[40] = { 0x40, BA_ORIGIN, 1, 0, 0x40, BA_AS_PATH, 0,
		     0x40, BA_NEXT_HOP, 4, 192, 0, 2, 1 };
  memcpy(attrs + 14, aggr, len);
  ea_list *a = bgp_decode_attrs(&s, attrs, 14 + len);
  bt_assert(a);
  if (!a)
    return;

  eattr *e = bgp_find_attr(a, BA_AGGREGATOR);
  bt_assert(expected ? e && get_u32(e->u.ptr->data) == expected : !e);
}

static int
t_aggregator(void)
{
  byte old[] = { 0xc0, BA_AGGREGATOR, 6, 0, 0, 192, 0, 2, 9,
		 0xc0, BA_AS4_AGGREGATOR, 8, 0, 0, 0, 0, 192, 0, 2, 9 };
  byte new[] = { 0xc0, BA_AGGREGATOR, 8, 0, 0, 0, 0, 192, 0, 2, 9 };
  check_aggregator(1, new, sizeof(new), 0);
  put_u32(new + 3, 65536);
  check_aggregator(1, new, sizeof(new), 65536);
  check_aggregator(0, old, 9, 0);
  put_u16(old + 3, AS_TRANS);
  check_aggregator(0, old, sizeof(old), AS_TRANS);
  put_u32(old + 12, 65536);
  check_aggregator(0, old, sizeof(old), 65536);
  return 1;
}

int
main(int argc, char *argv[])
{
  bt_init(argc, argv);
  bt_bird_init();
  bt_test_suite(t_aggregator, "Discard zero aggregator ASNs");
  return bt_exit_value();
}
