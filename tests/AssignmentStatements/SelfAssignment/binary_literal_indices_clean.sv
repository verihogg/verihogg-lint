module binary_literal_indices_clean;
  logic [7:0] q;
  int a[2], cursor;
  struct packed {logic [3:0] x; logic [3:0] y;} items[2];
  wire [7:0] w;
  function int next_index(); return cursor++; endfunction
  initial begin
    q[1'b0] = q[1'b1];
    q[1'b1] = q[1'b0];
    q[1'B0] = q[1'B1];
    q[1'b0] = q[1'B1];
    a[1'b0] = a[1'b1];
    items[1'b0].x = items[1'b1].x;
    items[1'b0].x = items[1'b0].y;
    q[1'b1:1'b0] = q[2:1];
    q[1'b0 +: 2] = q[1'b1 +: 2];
    q[1'b1 -: 2] = q[2 -: 2];
    q[1'b0 +: 2] = q[1'b0 +: 3];
    q[0] = q[1];
    a[2'b00] = a[2'b01];
    q[8'h00] = q[8'h01];
    q[next_index()] = q[next_index()];
    a[cursor++] = a[cursor++];
    q[1'B1] = q[1'b0];
    q[1'b0] = q[0];
    a[2'b00] = a[2'B01];
    a[2'b01] = a[3'B001];
    a[2'sb01] = a[2'B01];
    q[1'B0 +: 2] = q[1'b0 +: 3];
  end
  assign w[1'b0] = w[1'b1];
endmodule
