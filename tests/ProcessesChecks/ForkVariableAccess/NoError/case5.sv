package p;
  localparam int C = 5;
endpackage

module m;
  import p::*;

  initial begin
    fork : w
      $display("%0d", p::C);
    join : w
  end
endmodule
