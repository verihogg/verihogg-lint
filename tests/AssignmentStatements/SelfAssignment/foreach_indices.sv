module foreach_indices;
  int a[4], matrix[2][3], i;
  logic [31:0] q;
  struct packed {int x; int y;} items[4];
  initial begin
    foreach (a[i]) begin
      a[i] = a[i];
      q[i +: 4] = q[i +: 4];
      items[i].x = items[i].x;
      foreach (matrix[i,j]) begin
        matrix[i][j] = matrix[i][j];
      end
      a[i] = a[i];
      begin : shadowed
        int i;
        a[i] = a[i];
        a[i] = a[foreach_indices.i];
      end
    end
    foreach (matrix[,j]) matrix[0][j] = matrix[0][j];
    a[i] = a[i];
  end
  function void iterate();
    foreach (a[i]) a[i] = a[i];
  endfunction
endmodule
