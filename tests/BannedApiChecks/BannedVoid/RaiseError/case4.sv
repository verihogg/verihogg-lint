`define DO_VOID(x) $void(x)
module m;
  int x;

  function int value();
    return 1;
  endfunction

  initial begin
    x = `DO_VOID(value());
  end
endmodule
