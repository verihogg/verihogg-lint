module for_indices_clean;
  int a[4], cursor;
  logic [15:0] q;
  struct packed {int x; int y;} items[4];
  function int next_index(); return cursor++; endfunction
  initial begin
    for (int i = 0, j = 1; i < 3; i++) begin
      a[i] = a[j];
      items[i].x = items[j].x;
      items[i].x = items[i].y;
      q[i +: 4] = q[j +: 4];
      q[i +: 4] = q[i -: 4];
      a[i++] = a[i++];
      a[(i = 1)] = a[(i = 1)];
      a[next_index()] = a[next_index()];
    end
  end
endmodule
