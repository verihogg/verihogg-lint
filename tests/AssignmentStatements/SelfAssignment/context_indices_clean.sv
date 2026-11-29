module context_indices_clean(input int i, j);
  int a[4], cursor;
  function int next_index(); return cursor++; endfunction
  if (1) begin : generated
    function int i(); return cursor++; endfunction
    initial begin
      a[i] = a[i];
      a[i()] = a[i()];
      a[next_index()] = a[next_index()];
    end
  end
  if (1) begin : different
    int i;
    initial a[i] = a[context_indices_clean.i];
  end
  initial fork
    a[i] = a[j];
    a[cursor++] = a[cursor++];
  join
endmodule

interface context_bus_clean(input int i, j);
  int a[4];
  initial a[i] = a[j];
endinterface
