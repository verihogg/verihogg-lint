module variable_indices;
  int values[4];
  int i = 1, j = 2;
  function int next_index(); i++; return i; endfunction

  initial begin
    values[i] = values[i]; // expect-error at columns 5
    values[i] <= values[(i)]; // expect-error at columns 5
    values[i] = values[j];
    values[next_index] = values[next_index];
    values[next_index()] = values[next_index()];
    values[i++] = values[i++];

    begin : shadowed
      int i;
      values[i] = values[i]; // expect-error at columns 7
      values[i] = values[variable_indices.i];
    end
  end

  if (1) begin : generated_scope
    int next_index;
  end
endmodule
