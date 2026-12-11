module selectors;
  int values[4];
  int i, j;
  struct packed {int x; int y;} obj;
  initial begin
    values[i] = values[i]; // expect-error at columns 5
    values[1] <= values[1]; // expect-error at columns 5
    obj.x = obj.x; // expect-error at columns 5
    values[i] = values[j];
    obj.x = obj.y;
    values[i] = values[i] + 1;
    values[1] = values[2];
  end
endmodule
