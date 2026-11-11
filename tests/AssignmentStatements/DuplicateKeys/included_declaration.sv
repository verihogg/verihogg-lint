`ifndef FIRST_WIDTH
`define FIRST_WIDTH 4
`endif
`ifndef SECOND_WIDTH
`define SECOND_WIDTH 4
`endif

module included_declaration;
  initial begin : named
    typedef bit [`FIRST_WIDTH-1:0] Index;
`include "included_declaration.svh"
  end
  initial begin
    typedef bit [`SECOND_WIDTH-1:0] Index;
`include "included_declaration.svh"
  end
endmodule
