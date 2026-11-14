module slices_clean;
  logic [31:0] q;
  struct packed {logic [15:0] x; logic [15:0] y;} items[2];
  int i, j;
  function int next_index(); return i++; endfunction
  initial begin
    q[7:0] = q[15:8];
    q[i +: 4] = q[j +: 4];
    q[i +: 4] = q[i -: 4];
    q[i +: 4] = q[i +: 8];
    items[0].x[7:0] = items[1].x[7:0];
    items[0].x[7:0] = items[0].y[7:0];
    q[i++ +: 4] = q[i++ +: 4];
    q[next_index() +: 4] = q[next_index() +: 4];
    q[(i = 1) +: 4] = q[(i = 1) +: 4];
  end
endmodule
