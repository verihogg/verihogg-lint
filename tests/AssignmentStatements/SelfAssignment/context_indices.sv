module context_indices(input int i);
  int a[4], cursor;
  if (1) begin : selected
    int j;
    initial a[j] = a[j]; // expect-error at columns 13
  end
  for (genvar g = 0; g < 2; g++) begin : generated
    initial a[g] = a[g]; // expect-error at columns 13
  end
  if (1) begin : shadowed_function
    function int i(); return cursor++; endfunction
    initial a[i] = a[i];
  end
  initial fork
    begin : branch
      int i;
      a[i] = a[i]; // expect-error at columns 7
      a[i] = a[context_indices.i];
    end
  join
endmodule

interface context_bus(input int i, j);
  int a[4];
  initial begin
    a[i] = a[i]; // expect-error at columns 5
    a[i] = a[j];
  end
endinterface

interface context_legacy(i);
  input int i;
  int a[4];
  initial a[i] = a[i]; // expect-error at columns 11
endinterface
