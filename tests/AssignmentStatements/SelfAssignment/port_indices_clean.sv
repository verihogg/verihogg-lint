module port_indices_clean(input int i, j);
  int a[4];
  logic [15:0] q;
  initial begin
    a[i] = a[j];
    q[i +: 4] = q[j +: 4];
    q[i +: 4] = q[i -: 4];
  end
endmodule

module independent_function;
  int a[4], cursor;
  function int i(); return cursor++; endfunction
  initial a[i()] = a[i()];
endmodule
