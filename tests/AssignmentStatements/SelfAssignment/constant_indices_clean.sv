module constant_indices_clean #(parameter int P = 1, Q = 2);
  localparam int I = 1, J = 2, H = 7;
  typedef enum int {FIRST = 0, SECOND = 1} index_t;
  int a[4], cursor;
  logic [15:0] q;
  struct packed {int x; int y;} items[4];
  function int next_index(); return cursor++; endfunction
  initial begin
    a[P] = a[Q];
    a[I] = a[J];
    a[FIRST] = a[SECOND];
    q[H:0] = q[H:1];
    q[I +: 4] = q[J +: 4];
    items[FIRST].x = items[FIRST].y;
    a[next_index()] = a[next_index()];
    a[next_index] = a[next_index];
    a[cursor++] = a[cursor++];
    begin : shadowed
      localparam int I = 2;
      a[I] = a[constant_indices_clean.I];
    end
  end
endmodule
