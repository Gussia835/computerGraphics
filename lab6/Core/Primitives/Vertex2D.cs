using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace lab6.Core.Primitives
{
    public struct Vertex2D
    {
        public int x, y;
        public float z;
        public float r, g, b;

        // Поля для нормалей (для шейдинга Фонга)
        public double nx, ny, nz;
    }
}