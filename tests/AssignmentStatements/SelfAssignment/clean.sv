module clean;
  int a, b, i;
  string message;
  int values[4];
  struct packed {int x; int y;} obj;
  function int next_index(); i++; return i; endfunction
  initial begin
    a = b;
    a = a + 1;
    a = (a <= b);
    values[next_index()] = values[next_index()];
    values[i++] = values[i++];
    values[next_index] = values[next_index];
    obj.x = obj.y;
    {a,b} = obj;
    a = {a};
    a = int'(a);
    a = next_index();
    message = "message";
  end
endmodule
