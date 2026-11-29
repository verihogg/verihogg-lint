module foreach_indices_clean;
  int a[4], matrix[4][4], cursor;
  logic [31:0] q;
  struct packed {int x; int y;} items[4];
  function int next_index(); return cursor++; endfunction
  initial begin
    foreach (matrix[i,j]) begin
      matrix[i][j] = matrix[j][i];
      a[i] = a[j];
      items[i].x = items[j].x;
      q[i +: 4] = q[j +: 4];
      q[i +: 4] = q[i -: 4];
      a[cursor++] = a[cursor++];
      a[next_index()] = a[next_index()];
      foreach (a[i]) a[i] = a[j];
    end
  end
endmodule
