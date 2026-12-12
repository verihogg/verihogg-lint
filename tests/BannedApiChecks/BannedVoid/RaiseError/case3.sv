`define DO_VOID(x) $void(x)
module m;
  initial begin
    `DO_VOID(1);
  end
endmodule
