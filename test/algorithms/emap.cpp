#include <catch.hpp>

#include <cstdint>
#include <vector>

#include <lorina/genlib.hpp>
#include <lorina/super.hpp>
#include <mockturtle/algorithms/emap.hpp>
#include <mockturtle/algorithms/experimental/decompose_multioutput.hpp>
#include <mockturtle/algorithms/simulation.hpp>
#include <mockturtle/generators/arithmetic.hpp>
#include <mockturtle/io/genlib_reader.hpp>
#include <mockturtle/io/super_reader.hpp>
#include <mockturtle/networks/aig.hpp>
#include <mockturtle/networks/block.hpp>
#include <mockturtle/networks/klut.hpp>
#include <mockturtle/networks/xag.hpp>
#include <mockturtle/utils/tech_library.hpp>
#include <mockturtle/views/binding_view.hpp>
#include <mockturtle/views/cell_view.hpp>
#include <mockturtle/views/dont_touch_view.hpp>

using namespace mockturtle;

std::string const test_library = "GATE   inv1    1 O=!a;            PIN * INV 1 999 0.9 0.3 0.9 0.3\n"
                                 "GATE   inv2    2 O=!a;            PIN * INV 2 999 1.0 0.1 1.0 0.1\n"
                                 "GATE   nand2   2 O=!(a*b);        PIN * INV 1 999 1.0 0.2 1.0 0.2\n"
                                 "GATE   and2    3 O=a*b;           PIN * INV 1 999 1.7 0.2 1.7 0.2\n"
                                 "GATE   xor2    4 O=a^b;           PIN * UNKNOWN 2 999 1.9 0.5 1.9 0.5\n"
                                 "GATE   mig3    3 O=a*b+a*c+b*c;   PIN * INV 1 999 2.0 0.2 2.0 0.2\n"
                                 "GATE   xor3    5 O=a^b^c;         PIN * UNKNOWN 2 999 3.0 0.5 3.0 0.5\n"
                                 "GATE   buf     2 O=a;             PIN * NONINV 1 999 1.0 0.0 1.0 0.0\n"
                                 "GATE   zero    0 O=CONST0;\n"
                                 "GATE   one     0 O=CONST1;\n"
                                 "GATE   ha      5 C=a*b;           PIN * INV 1 999 1.7 0.4 1.7 0.4\n"
                                 "GATE   ha      5 S=!a*b+a*!b;     PIN * INV 1 999 2.1 0.4 2.1 0.4\n"
                                 "GATE   fa      6 C=a*b+a*c+b*c;   PIN * INV 1 999 2.1 0.4 2.1 0.4\n"
                                 "GATE   fa      6 S=a^b^c;         PIN * INV 1 999 3.0 0.4 3.0 0.4";

std::string const large_library = "GATE   inv1    1 O=!a;            PIN * INV 1 999 0.9 0.3 0.9 0.3\n"
                                  "GATE   inv2    2 O=!a;            PIN * INV 2 999 1.0 0.1 1.0 0.1\n"
                                  "GATE   nand2   2 O=!(a*b);        PIN * INV 1 999 1.0 0.2 1.0 0.2\n"
                                  "GATE   xor2    5 O=a^b;           PIN * UNKNOWN 2 999 1.9 0.5 1.9 0.5\n"
                                  "GATE   mig3    3 O=a*b+a*c+b*c;   PIN * INV 1 999 2.0 0.2 2.0 0.2\n"
                                  "GATE   buf     2 O=a;             PIN * NONINV 1 999 1.0 0.0 1.0 0.0\n"
                                  "GATE   zero    0 O=CONST0;\n"
                                  "GATE   one     0 O=CONST1;\n"
                                  "GATE   nand8   8 O=!(a*b*c*d*e*f*g*h);   PIN * INV 1 999 4.0 0.2 4.0 0.2\n";

std::string const super_library = "test.genlib\n"
                                  "3\n"
                                  "2\n"
                                  "6\n"
                                  "* nand2 1 0\n"
                                  "inv1 3\n"
                                  "* nand2 2 4\n"
                                  "\0";

TEST_CASE( "Emap on MAJ3", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto f = aig.create_maj( a, b, c );
  aig.create_po( f );

  emap_params ps;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  CHECK( luts.size() == 6u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 1u );
  CHECK( luts.num_gates() == 1u );
  CHECK( st.area == 3.0f );
  CHECK( st.delay == 2.0f );
}

TEST_CASE( "Emap on bad MAJ3 and constant output", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto f = aig.create_maj( a, aig.create_maj( a, b, c ), c );
  aig.create_po( f );
  aig.create_po( aig.get_constant( true ) );

  emap_params ps;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  CHECK( luts.size() == 6u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 2u );
  CHECK( luts.num_gates() == 1u );
  CHECK( st.area == 3.0f );
  CHECK( st.delay == 2.0f );
}

TEST_CASE( "Emap on full adder 1", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto [sum, carry] = full_adder( aig, a, b, c );
  aig.create_po( sum );
  aig.create_po( carry );

  emap_params ps;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 7u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 2u );
  CHECK( luts.num_gates() == 2u );
  CHECK( st.area > 8.0f - eps );
  CHECK( st.area < 8.0f + eps );
  CHECK( st.delay > 3.0f - eps );
  CHECK( st.delay < 3.0f + eps );
}

TEST_CASE( "Emap on full adder 2", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3, classification_type::p_configurations> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto [sum, carry] = full_adder( aig, a, b, c );
  aig.create_po( sum );
  aig.create_po( carry );

  emap_params ps;
  ps.cut_enumeration_ps.minimize_truth_table = false;
  ps.ela_rounds = 1;
  ps.eswp_rounds = 2;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 7u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 2u );
  CHECK( luts.num_gates() == 2u );
  CHECK( st.area > 8.0f - eps );
  CHECK( st.area < 8.0f + eps );
  CHECK( st.delay > 3.0f - eps );
  CHECK( st.delay < 3.0f + eps );
}

TEST_CASE( "Emap on full adder 1 with cells", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto [sum, carry] = full_adder( aig, a, b, c );
  aig.create_po( sum );
  aig.create_po( carry );

  emap_params ps;
  emap_stats st;
  cell_view<block_network> luts = emap( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 7u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 2u );
  CHECK( luts.num_gates() == 2u );
  CHECK( st.area > 8.0f - eps );
  CHECK( st.area < 8.0f + eps );
  CHECK( st.delay > 3.0f - eps );
  CHECK( st.delay < 3.0f + eps );
}

TEST_CASE( "Emap on full adder 2 with cells", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3, classification_type::p_configurations> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto [sum, carry] = full_adder( aig, a, b, c );
  aig.create_po( sum );
  aig.create_po( carry );

  emap_params ps;
  ps.cut_enumeration_ps.minimize_truth_table = false;
  ps.ela_rounds = 1;
  ps.eswp_rounds = 2;
  emap_stats st;
  cell_view<block_network> luts = emap( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 7u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 2u );
  CHECK( luts.num_gates() == 2u );
  CHECK( st.area > 8.0f - eps );
  CHECK( st.area < 8.0f + eps );
  CHECK( st.delay > 3.0f - eps );
  CHECK( st.delay < 3.0f + eps );
}

/* Check the selected output pin and the complete physical cell, including unused pins. */
static void check_output_cell( cell_view<block_network> const& mapped, uint32_t po, std::string const& name, uint32_t pin )
{
  CAPTURE( po );
  auto const f = mapped.po_at( po );
  auto const n = mapped.get_node( f );
  REQUIRE( mapped.has_cell( n ) );
  auto const& cell = mapped.get_cell( n );
  CHECK( cell.name == name );
  CHECK( mapped.get_output_pin( f ) == pin );
  REQUIRE( mapped.num_outputs( n ) == cell.gates.size() );
  for ( auto i = 0u; i < cell.gates.size(); ++i )
    CHECK( mapped.node_function_pin( n, i ) == cell.gates[i].function );
}

TEST_CASE( "Emap retains the half-adder sum when an AND3 absorbs the carry", "[emap]" )
{
  std::string const library = "GATE INV 0.4 Y=!a; PIN * UNKNOWN 1 999 0.25 0 0.25 0\n"
                              "GATE BUF 0.4 Y=a; PIN * UNKNOWN 1 999 0.25 0 0.25 0\n"
                              "GATE AND2 2 Y=a*b; PIN * UNKNOWN 1 999 1 0 1 0\n"
                              "GATE XOR 2 Y=a^b; PIN * UNKNOWN 1 999 1 0 1 0\n"
                              "GATE AND3 1 Y=a*b*c; PIN * UNKNOWN 1 999 1 0 1 0\n";
  std::string const carry_row = "GATE HA 1 C=a*b; PIN * UNKNOWN 1 999 1 0 1 0\n";
  std::string const sum_row = "GATE HA 1 S=a^b; PIN * UNKNOWN 1 999 1 0 1 0\n";

  xag_network xag;
  auto const a = xag.create_pi();
  auto const b = xag.create_pi();
  auto const d = xag.create_pi();
  auto const sum_first = GENERATE( false, true );
  CAPTURE( sum_first );
  xag_network::signal carry, sum;
  if ( sum_first )
  {
    sum = xag.create_xor( a, b );
    carry = xag.create_and( a, b );
  }
  else
  {
    carry = xag.create_and( a, b );
    sum = xag.create_xor( a, b );
  }
  xag.create_po( sum );
  xag.create_po( xag.create_and( carry, d ) );
  /* Also check the lower-index sum through an inverter. */
  if ( sum_first )
    xag.create_po( !sum );
  auto const expected_area = sum_first ? 2.4 : 2.0;

  emap_params ps;
  ps.map_multioutput = true;
  ps.area_flow_rounds = 1;
  ps.ela_rounds = 0;

  for ( auto const sum_pin : { 1u, 0u } )
  {
    CAPTURE( sum_pin );
    std::istringstream in( library + ( sum_pin == 1 ? carry_row + sum_row : sum_row + carry_row ) );
    std::vector<gate> gates;
    REQUIRE( lorina::read_genlib( in, genlib_reader( gates ) ) == lorina::return_code::success );
    tech_library<3> lib( gates );

    emap_stats st;
    auto const klut = emap_klut( xag, lib, ps, &st );
    REQUIRE_FALSE( st.mapping_error );
    REQUIRE( klut.num_pos() == xag.num_pos() );
    auto const driver = klut.get_node( klut.po_at( 0 ) );
    REQUIRE( klut.has_binding( driver ) );
    CHECK( klut.get_binding( driver ).name == "HA" );
    CHECK( klut.get_binding( driver ).output_name == "S" );
    CHECK( st.multioutput_gates == 1u );
    CHECK( st.area == Approx( expected_area ) );

    auto const mapped = emap( xag, lib, ps, &st );
    REQUIRE_FALSE( st.mapping_error );
    REQUIRE( mapped.num_pos() == xag.num_pos() );
    CHECK( st.multioutput_gates == 1u );
    CHECK( st.area == Approx( expected_area ) );
    CHECK( mapped.compute_area() == Approx( expected_area ) );
    auto const tt = simulate<kitty::static_truth_table<3>>( decompose_multioutput<block_network, klut_network>( mapped ) );
    CHECK( tt[0]._bits == 0x66 );
    CHECK( tt[1]._bits == 0x80 );
    CHECK( simulate<kitty::static_truth_table<3>>( klut ) == tt );
    check_output_cell( mapped, 0, "HA", sum_pin );
    check_output_cell( mapped, 1, "AND3", 0 );
    if ( sum_first )
    {
      CHECK( tt[2]._bits == 0x99 );
      check_output_cell( mapped, 2, "INV", 0 );
    }
  }
}

TEST_CASE( "Emap keeps an independently rematched half-adder carry", "[emap]" )
{
  std::istringstream in( "GATE inv 2 O=!a; PIN * INV 1 999 8 0 8 0\n"
                         "GATE buf 1 O=a; PIN * NONINV 1 999 1 0 1 0\n"
                         "GATE and2 6 O=a*b; PIN * NONINV 1 999 1 0 1 0\n"
                         "GATE xor2 6 O=a^b; PIN * UNKNOWN 1 999 1 0 1 0\n"
                         "GATE andor 5 O=a*(b+c); PIN * NONINV 1 999 2 0 2 0\n"
                         "GATE maj3 5 O=a*b+b*c+a*c; PIN * NONINV 1 999 1 0 1 0\n"
                         "GATE xor3 6 O=a^b^c; PIN * UNKNOWN 1 999 1 0 1 0\n"
                         "GATE HA 3 C=a*b; PIN * NONINV 1 999 1 0 1 0\n"
                         "GATE HA 3 S=a^b; PIN * UNKNOWN 1 999 1 0 1 0\n"
                         "GATE FA 4 C=a*b+b*c+a*c; PIN * NONINV 1 999 3 0 3 0\n"
                         "GATE FA 4 S=a^b^c; PIN * UNKNOWN 1 999 1 0 1 0\n" );
  std::vector<gate> gates;
  REQUIRE( lorina::read_genlib( in, genlib_reader( gates ) ) == lorina::return_code::success );
  tech_library<3> lib( gates );

  xag_network xag;
  auto const a = xag.create_pi();
  auto const b = xag.create_pi();
  auto const c = xag.create_pi();
  auto const maj = xag.create_maj( a, b, c );
  auto const carry = xag.create_and( maj, a );
  auto const sum = xag.create_xor( maj, a );
  /* Build parity through the carry so the FA match causes the carry to be rematched. */
  auto const all = xag.create_and( carry, xag.create_and( b, c ) );
  auto const one = xag.create_and( !maj, xag.create_or( a, xag.create_or( b, c ) ) );
  xag.create_po( xag.create_or( all, one ) );
  xag.create_po( carry );
  xag.create_po( sum );

  emap_params ps;
  ps.map_multioutput = true;
  ps.use_match_alternatives = false;
  ps.required_times = { 1, 2, 6 };
  ps.area_flow_rounds = 1;
  ps.ela_rounds = 0;
  emap_stats st;
  auto const mapped = emap( xag, lib, ps, &st );
  REQUIRE_FALSE( st.mapping_error );
  REQUIRE( mapped.num_pos() == 3u );
  CHECK( st.multioutput_gates == 2u );
  CHECK( st.area == Approx( 12.0 ) );
  CHECK( mapped.compute_area() == Approx( 12.0 ) );
  auto const tt = simulate<kitty::static_truth_table<3>>( decompose_multioutput<block_network, klut_network>( mapped ) );
  CHECK( tt[0]._bits == 0x96 );
  CHECK( tt[1]._bits == 0xa8 );
  CHECK( tt[2]._bits == 0x42 );

  check_output_cell( mapped, 0, "FA", 1 );
  check_output_cell( mapped, 1, "andor", 0 );
  check_output_cell( mapped, 2, "HA", 1 );
}

TEST_CASE( "Emap on ripple carry adder with multi-output gates", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library_params tps;
  tps.load_multioutput_gates_single = false;
  tech_library<3, classification_type::p_configurations> lib( gates, tps );

  aig_network aig;
  
  std::vector<aig_network::signal> a( 8 ), b( 8 );
  std::generate( a.begin(), a.end(), [&aig]() { return aig.create_pi(); } );
  std::generate( b.begin(), b.end(), [&aig]() { return aig.create_pi(); } );
  auto carry = aig.get_constant( false );

  carry_ripple_adder_inplace( aig, a, b, carry );

  std::for_each( a.begin(), a.end(), [&]( auto f ) { aig.create_po( f ); } );
  aig.create_po( carry );

  emap_params ps;
  ps.map_multioutput = true;
  ps.area_oriented_mapping = true;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 34u );
  CHECK( luts.num_pis() == 16u );
  CHECK( luts.num_pos() == 9u );
  CHECK( luts.num_gates() == 16u );
  CHECK( st.area > 47.0f - eps );
  CHECK( st.area < 47.0f + eps );
  CHECK( st.delay > 17.3f - eps );
  CHECK( st.delay < 17.3f + eps );
  CHECK( st.multioutput_gates == 8 );
}

TEST_CASE( "Emap on ripple carry adder with multi-output cells", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library_params tps;
  tps.load_multioutput_gates_single = false;
  tech_library<3, classification_type::p_configurations> lib( gates, tps );

  aig_network aig;
  
  std::vector<aig_network::signal> a( 8 ), b( 8 );
  std::generate( a.begin(), a.end(), [&aig]() { return aig.create_pi(); } );
  std::generate( b.begin(), b.end(), [&aig]() { return aig.create_pi(); } );
  auto carry = aig.get_constant( false );

  carry_ripple_adder_inplace( aig, a, b, carry );

  std::for_each( a.begin(), a.end(), [&]( auto f ) { aig.create_po( f ); } );
  aig.create_po( carry );

  emap_params ps;
  ps.map_multioutput = true;
  ps.area_oriented_mapping = true;
  emap_stats st;
  cell_view<block_network> luts = emap( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 26u );
  CHECK( luts.num_pis() == 16u );
  CHECK( luts.num_pos() == 9u );
  CHECK( luts.num_gates() == 8u );
  CHECK( st.area > 47.0f - eps );
  CHECK( st.area < 47.0f + eps );
  CHECK( st.delay > 17.3f - eps );
  CHECK( st.delay < 17.3f + eps );
  CHECK( st.multioutput_gates == 8 );
}

TEST_CASE( "Emap on multiplier with multi-output gates", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library_params tps;
  tps.load_minimum_size_only = false;
  tps.load_multioutput_gates_single = true;
  tech_library<3> lib( gates, tps );

  aig_network aig;

  std::vector<typename aig_network::signal> a( 8 ), b( 8 );
  std::generate( a.begin(), a.end(), [&aig]() { return aig.create_pi(); } );
  std::generate( b.begin(), b.end(), [&aig]() { return aig.create_pi(); } );

  for ( auto const& o : carry_ripple_multiplier( aig, a, b ) )
  {
    aig.create_po( o );
  }

  CHECK( aig.num_pis() == 16 );
  CHECK( aig.num_pos() == 16 );

  emap_params ps;
  ps.map_multioutput = true;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 235u );
  CHECK( luts.num_pis() == 16u );
  CHECK( luts.num_pos() == 16u );
  CHECK( luts.num_gates() == 217u );
  CHECK( st.area > 612.0f - eps );
  CHECK( st.area < 612.0f + eps );
  CHECK( st.delay > 33.60f - eps );
  CHECK( st.delay < 33.60f + eps );
  CHECK( st.multioutput_gates == 40 );
}

TEST_CASE( "Emap with inverters", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto f1 = aig.create_and( !a, b );
  const auto f2 = aig.create_and( f1, !c );

  aig.create_po( f2 );

  emap_params ps;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 9u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 1u );
  CHECK( luts.num_gates() == 4u );
  CHECK( st.area > 8.0f - eps );
  CHECK( st.area < 8.0f + eps );
  CHECK( st.delay > 4.3f - eps );
  CHECK( st.delay < 4.3f + eps );
}

TEST_CASE( "Emap with inverters minimization", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto f = aig.create_maj( !a, !b, !c );
  aig.create_po( f );

  emap_params ps;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 7u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 1u );
  CHECK( luts.num_gates() == 2u );
  CHECK( st.area > 4.0f - eps );
  CHECK( st.area < 4.0f + eps );
  CHECK( st.delay > 2.9f - eps );
  CHECK( st.delay < 2.9f + eps );
}

TEST_CASE( "Emap on buffer and constant outputs", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3, classification_type::np_configurations> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();
  const auto d = aig.create_pi();

  const auto n5 = aig.create_and( a, d );
  const auto n6 = aig.create_and( a, !c );
  const auto n7 = aig.create_and( !c, n5 );
  const auto n8 = aig.create_and( c, n6 );
  const auto n9 = aig.create_and( !n6, n7 );
  const auto n10 = aig.create_and( n7, n8 );
  const auto n11 = aig.create_and( a, n10 );
  const auto n12 = aig.create_and( !d, n11 );
  const auto n13 = aig.create_and( !d, !n7 );
  const auto n14 = aig.create_and( !n6, !n7 );

  aig.create_po( aig.get_constant( true ) );
  aig.create_po( b );
  aig.create_po( n9 );
  aig.create_po( n12 );
  aig.create_po( !n13 );
  aig.create_po( n14 );

  emap_params ps;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 10u );
  CHECK( luts.num_pis() == 4u );
  CHECK( luts.num_pos() == 6u );
  CHECK( luts.num_gates() == 4u );
  CHECK( st.area > 7.0f - eps );
  CHECK( st.area < 7.0f + eps );
  CHECK( st.delay > 1.9f - eps );
  CHECK( st.delay < 1.9f + eps );
}

TEST_CASE( "Emap with boolean matching", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( large_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<8> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();
  const auto d = aig.create_pi();
  const auto e = aig.create_pi();
  const auto f = aig.create_pi();
  const auto g = aig.create_pi();
  const auto h = aig.create_pi();

  const auto f1 = aig.create_and( !a, b );
  const auto f2 = aig.create_and( f1, !c );
  const auto f3 = aig.create_and( d, e );
  const auto f4 = aig.create_and( f, !g );
  const auto f5 = aig.create_and( f4, h );
  const auto f6 = aig.create_and( f2, f3 );
  const auto f7 = aig.create_and( f5, f6 );

  aig.create_po( f7 );

  emap_params ps;
  ps.matching_mode = emap_params::boolean;
  emap_stats st;
  cell_view<block_network> ntk = emap<8>( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( ntk.size() == 27u );
  CHECK( ntk.num_pis() == 8u );
  CHECK( ntk.num_pos() == 1u );
  CHECK( ntk.num_gates() == 17u );
  CHECK( st.area > 24.0f - eps );
  CHECK( st.area < 24.0f + eps );
  CHECK( st.delay > 8.5f - eps );
  CHECK( st.delay < 8.5f + eps );
}

TEST_CASE( "Emap with structural matching", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( large_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<8> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();
  const auto d = aig.create_pi();
  const auto e = aig.create_pi();
  const auto f = aig.create_pi();
  const auto g = aig.create_pi();
  const auto h = aig.create_pi();

  const auto f1 = aig.create_and( !a, b );
  const auto f2 = aig.create_and( f1, !c );
  const auto f3 = aig.create_and( d, e );
  const auto f4 = aig.create_and( f, !g );
  const auto f5 = aig.create_and( f4, h );
  const auto f6 = aig.create_and( f2, f3 );
  const auto f7 = aig.create_and( f5, f6 );

  aig.create_po( f7 );

  emap_params ps;
  ps.matching_mode = emap_params::structural;
  emap_stats st;
  cell_view<block_network> ntk = emap<8>( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( ntk.size() == 15u );
  CHECK( ntk.num_pis() == 8u );
  CHECK( ntk.num_pos() == 1u );
  CHECK( ntk.num_gates() == 5u );
  CHECK( st.area > 12.0f - eps );
  CHECK( st.area < 12.0f + eps );
  CHECK( st.delay > 5.8f - eps );
  CHECK( st.delay < 5.8f + eps );
}

TEST_CASE( "Emap with hybrid matching", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( large_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<8> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();
  const auto d = aig.create_pi();
  const auto e = aig.create_pi();
  const auto f = aig.create_pi();
  const auto g = aig.create_pi();
  const auto h = aig.create_pi();

  const auto f1 = aig.create_and( !a, b );
  const auto f2 = aig.create_and( f1, !c );
  const auto f3 = aig.create_and( d, e );
  const auto f4 = aig.create_and( f, !g );
  const auto f5 = aig.create_and( f4, h );
  const auto f6 = aig.create_and( f2, f3 );
  const auto f7 = aig.create_and( f5, f6 );

  aig.create_po( f7 );

  emap_params ps;
  ps.matching_mode = emap_params::hybrid;
  emap_stats st;
  cell_view<block_network> ntk = emap<8>( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( ntk.size() == 15u );
  CHECK( ntk.num_pis() == 8u );
  CHECK( ntk.num_pos() == 1u );
  CHECK( ntk.num_gates() == 5u );
  CHECK( st.area > 12.0f - eps );
  CHECK( st.area < 12.0f + eps );
  CHECK( st.delay > 5.8f - eps );
  CHECK( st.delay < 5.8f + eps );
}

TEST_CASE( "Emap with arrival times", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( large_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<6> lib( gates );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();
  const auto d = aig.create_pi();
  const auto e = aig.create_pi();
  const auto f = aig.create_pi();
  const auto g = aig.create_pi();
  const auto h = aig.create_pi();

  const auto f1 = aig.create_and( !a, b );
  const auto f2 = aig.create_and( f1, !c );
  const auto f3 = aig.create_and( d, e );
  const auto f4 = aig.create_and( f, !g );
  const auto f5 = aig.create_and( f4, h );
  const auto f6 = aig.create_and( f2, f3 );
  const auto f7 = aig.create_and( f5, f6 );

  aig.create_po( f7 );

  emap_params ps;
  ps.matching_mode = emap_params::boolean;
  emap_stats st;

  ps.arrival_times = std::vector<double>( 8 );
  ps.arrival_times[0] = 0.0;
  ps.arrival_times[1] = 1.0;
  ps.arrival_times[2] = 2.0;
  ps.arrival_times[3] = 3.0;
  ps.arrival_times[4] = 4.0;
  ps.arrival_times[5] = 5.0;
  ps.arrival_times[6] = 6.0;
  ps.arrival_times[7] = 7.0;

  cell_view<block_network> ntk = emap<6>( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( ntk.size() == 27u );
  CHECK( ntk.num_pis() == 8u );
  CHECK( ntk.num_pos() == 1u );
  CHECK( ntk.num_gates() == 17u );
  CHECK( st.area > 24.0f - eps );
  CHECK( st.area < 24.0f + eps );
  CHECK( st.delay > 12.6f - eps );
  CHECK( st.delay < 12.6f + eps );
}

TEST_CASE( "Emap with global required times", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<6> lib( gates );

  aig_network aig;
  
  std::vector<aig_network::signal> a( 8 ), b( 8 );
  std::generate( a.begin(), a.end(), [&aig]() { return aig.create_pi(); } );
  std::generate( b.begin(), b.end(), [&aig]() { return aig.create_pi(); } );
  auto carry = aig.get_constant( false );

  carry_ripple_adder_inplace( aig, a, b, carry );

  std::for_each( a.begin(), a.end(), [&]( auto f ) { aig.create_po( f ); } );
  aig.create_po( carry );

  emap_params ps;
  ps.matching_mode = emap_params::boolean;
  ps.required_time = 20.0; // real delay 15.7
  emap_stats st;

  cell_view<block_network> ntk = emap<6>( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( ntk.size() == 34 );
  CHECK( ntk.num_pis() == 16u );
  CHECK( ntk.num_pos() == 9u );
  CHECK( ntk.num_gates() == 16u );
  CHECK( st.area > 63.0f - eps );
  CHECK( st.area < 63.0f + eps );
  CHECK( st.delay < 20.0f + eps );
}

TEST_CASE( "Emap with required times", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<6> lib( gates );

  aig_network aig;
  
  std::vector<aig_network::signal> a( 8 ), b( 8 );
  std::generate( a.begin(), a.end(), [&aig]() { return aig.create_pi(); } );
  std::generate( b.begin(), b.end(), [&aig]() { return aig.create_pi(); } );
  auto carry = aig.get_constant( false );

  carry_ripple_adder_inplace( aig, a, b, carry );

  emap_params ps;
  ps.matching_mode = emap_params::boolean;
  // ps.required_time = 20.0; // real delay 15.7
  emap_stats st;

  std::for_each( a.begin(), a.end(), [&]( auto f ) { aig.create_po( f ); ps.required_times.push_back( 19.0 ); } );
  aig.create_po( carry );
  ps.required_times.push_back( 20.0 );

  cell_view<block_network> ntk = emap<6>( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( ntk.size() == 34 );
  CHECK( ntk.num_pis() == 16u );
  CHECK( ntk.num_pos() == 9u );
  CHECK( ntk.num_gates() == 16u );
  CHECK( st.area > 63.0f - eps );
  CHECK( st.area < 63.0f + eps );
  CHECK( st.delay < 20.0f + eps );
}

TEST_CASE( "Emap with required time relaxation", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<6> lib( gates );

  aig_network aig;
  
  std::vector<aig_network::signal> a( 8 ), b( 8 );
  std::generate( a.begin(), a.end(), [&aig]() { return aig.create_pi(); } );
  std::generate( b.begin(), b.end(), [&aig]() { return aig.create_pi(); } );
  auto carry = aig.get_constant( false );

  carry_ripple_adder_inplace( aig, a, b, carry );

  std::for_each( a.begin(), a.end(), [&]( auto f ) { aig.create_po( f ); } );
  aig.create_po( carry );

  emap_params ps;
  ps.matching_mode = emap_params::boolean;
  ps.relax_required = 27.5; // real delay 15.7
  emap_stats st;

  cell_view<block_network> ntk = emap<6>( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( ntk.size() == 34 );
  CHECK( ntk.num_pis() == 16u );
  CHECK( ntk.num_pos() == 9u );
  CHECK( ntk.num_gates() == 16u );
  CHECK( st.area > 63.0f - eps );
  CHECK( st.area < 63.0f + eps );
  CHECK( st.delay < 20.0f + eps );
}

TEST_CASE( "Emap with supergates", "[emap]" )
{
  std::vector<gate> gates;
  super_lib super_data;

  std::istringstream in_lib( test_library );
  auto result = lorina::read_genlib( in_lib, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  std::istringstream in_super( super_library );
  result = lorina::read_super( in_super, super_reader( super_data ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3, classification_type::p_configurations> lib( gates, super_data );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto n4 = aig.create_and( a, b );
  const auto n5 = aig.create_and( b, c );
  const auto f = aig.create_and( n4, n5 );
  aig.create_po( f );

  emap_params ps;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 8u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 1u );
  CHECK( luts.num_gates() == 3u );
  CHECK( st.area == 9.0f );
  CHECK( st.delay > 3.4f - eps );
  CHECK( st.delay < 3.4f + eps );
}

TEST_CASE( "Emap with supergates 2", "[emap]" )
{
  std::vector<gate> gates;
  super_lib super_data;

  std::istringstream in_lib( test_library );
  auto result = lorina::read_genlib( in_lib, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  std::istringstream in_super( super_library );
  result = lorina::read_super( in_super, super_reader( super_data ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3, classification_type::p_configurations> lib( gates, super_data );

  aig_network aig;
  const auto a = aig.create_pi();
  const auto b = aig.create_pi();
  const auto c = aig.create_pi();

  const auto n4 = aig.create_and( a, b );
  const auto n5 = aig.create_and( b, c );
  const auto f = aig.create_and( n4, n5 );
  aig.create_po( f );

  emap_params ps;
  emap_stats st;
  cell_view<block_network> luts = emap( aig, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 8u );
  CHECK( luts.num_pis() == 3u );
  CHECK( luts.num_pos() == 1u );
  CHECK( luts.num_gates() == 3u );
  CHECK( st.area == 9.0f );
  CHECK( st.delay > 3.4f - eps );
  CHECK( st.delay < 3.4f + eps );
}

TEST_CASE( "Emap on circuit with don't touch gates", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3, classification_type::np_configurations> lib( gates );

  klut_network klut;
  const auto a = klut.create_pi();
  const auto b = klut.create_pi();
  const auto c = klut.create_pi();
  const auto d = klut.create_pi();

  const auto n5 = klut.create_xor( c, d );
  const auto n6 = klut.create_not( n5 );
  const auto n7 = klut.create_xor( a, b );
  const auto sum = klut.create_xor( n6, n7 );
  const auto carry = klut.create_maj( a, b, n5 );

  klut.create_po( sum );
  klut.create_po( carry );

  binding_view<klut_network> b_klut{ klut, gates };
  dont_touch_view<binding_view<klut_network>> db_klut{ b_klut };

  db_klut.add_binding( klut.get_node( n5 ), 3 );
  db_klut.select_dont_touch( klut.get_node( n5 ) );
  db_klut.add_binding( klut.get_node( n6 ), 0 );
  db_klut.select_dont_touch( klut.get_node( n6 ) );

  emap_params ps;
  ps.map_multioutput = true;
  ps.area_oriented_mapping = true;
  emap_stats st;
  binding_view<klut_network> luts = emap_klut( klut, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 10u );
  CHECK( luts.num_pis() == 4u );
  CHECK( luts.num_pos() == 2u );
  CHECK( luts.num_gates() == 4u );
  CHECK( st.area > 11.0f - eps );
  CHECK( st.area < 11.0f + eps );
  CHECK( st.delay > 5.8f - eps );
  CHECK( st.delay < 5.8f + eps );
}

TEST_CASE( "Emap on circuit with don't touch cells", "[emap]" )
{
  std::vector<gate> gates;

  std::istringstream in( test_library );
  auto result = lorina::read_genlib( in, genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  tech_library<3, classification_type::np_configurations> lib( gates );

  klut_network klut;
  const auto a = klut.create_pi();
  const auto b = klut.create_pi();
  const auto c = klut.create_pi();
  const auto d = klut.create_pi();

  const auto n5 = klut.create_xor( c, d );
  const auto n6 = klut.create_not( n5 );
  const auto n7 = klut.create_xor( a, b );
  const auto sum = klut.create_xor( n6, n7 );
  const auto carry = klut.create_maj( a, b, n5 );

  klut.create_po( sum );
  klut.create_po( carry );

  binding_view<klut_network> b_klut{ klut, gates };
  dont_touch_view<binding_view<klut_network>> db_klut{ b_klut };

  db_klut.add_binding( klut.get_node( n5 ), 3 );
  db_klut.select_dont_touch( klut.get_node( n5 ) );
  db_klut.add_binding( klut.get_node( n6 ), 0 );
  db_klut.select_dont_touch( klut.get_node( n6 ) );

  emap_params ps;
  ps.map_multioutput = true;
  ps.area_oriented_mapping = true;
  emap_stats st;
  cell_view<block_network> luts = emap( klut, lib, ps, &st );

  const float eps{ 0.005f };

  CHECK( luts.size() == 9u );
  CHECK( luts.num_pis() == 4u );
  CHECK( luts.num_pos() == 2u );
  CHECK( luts.num_gates() == 3u );
  CHECK( st.area > 11.0f - eps );
  CHECK( st.area < 11.0f + eps );
  CHECK( st.delay > 5.8f - eps );
  CHECK( st.delay < 5.8f + eps );
}