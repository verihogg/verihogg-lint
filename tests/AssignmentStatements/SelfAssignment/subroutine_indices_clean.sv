module subroutine_indices_clean;
  int a[4], i, cursor;
  logic [15:0] q;
  struct packed {int x; int y;} items[4];
  function int next_index(); return cursor++; endfunction
  function automatic void f(input int i, j);
    int k;
    a[i] = a[j];
    a[i] = a[k];
    a[i] = a[subroutine_indices_clean.i];
    q[i +: 4] = q[j +: 4];
    items[i].x = items[i].y;
    a[next_index()] = a[next_index()];
    a[next_index] = a[next_index];
    a[i++] = a[i++];
    begin : inner
      int i;
      a[i] = a[subroutine_indices_clean.i];
    end
  endfunction
  task automatic t;
    input int i, j;
    int k;
    a[i] = a[j];
    a[k] = a[i];
    a[next_index()] = a[next_index()];
  endtask
endmodule
