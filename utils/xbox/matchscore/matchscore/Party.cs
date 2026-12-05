using System;
using System.Collections.Generic;
using System.Text;

namespace MatchScore
{
    class Party
    {
        int mSize;

        public int Size
        {
            get
            {
                return mSize;
            }
        }

        public Party(int size)
        {
            mSize = size;
        }

        public Party CreateCopy()
        {
            Party party = new Party(mSize);
            return party;
        }

        public void AddPlayer()
        {
            mSize += 1;
        }
    }
}
