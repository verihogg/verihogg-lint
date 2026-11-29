module timing_include;
`define WIDTH 2
`include "timing_scope.svh"
`undef WIDTH
`define WIDTH 4
`include "timing_scope.svh"
`undef WIDTH
endmodule
