`ifndef ANON_FIRST_WIDTH
`define ANON_FIRST_WIDTH 2
`endif
`ifndef ANON_SECOND_WIDTH
`define ANON_SECOND_WIDTH 4
`endif

module anonymous_include;
  initial begin
    int values[bit [`ANON_FIRST_WIDTH-1:0]];
`include "anonymous_keys.svh"
  end
  initial begin
    int values[bit [`ANON_SECOND_WIDTH-1:0]];
`include "anonymous_keys.svh"
  end
endmodule
`undef ANON_FIRST_WIDTH
`undef ANON_SECOND_WIDTH
