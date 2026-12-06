module m;
  function automatic int f(int a);
    return a;
  endfunction

  initial begin
    fork : w
      $display("%0d", f(5));
    join : w
  end
endmodule
