using System;
using System.Collections.Generic;
using System.Text;

namespace MatchScore
{
    class Team
    {
        List<Party> mMembers = new List<Party>();

        public Team()
        {
        }

        public Team(TeamLayoutEnum layout)
        {
            int num1Parties = 0;
            int num2Parties = 0;
            int num3Parties = 0;
            int num4Parties = 0;
            switch (layout)
            {
                case TeamLayoutEnum.PL_1:
                    num1Parties = 1;
                    break;
                case TeamLayoutEnum.PL_1_1:
                    num1Parties = 2;
                    break;
                case TeamLayoutEnum.PL_1_1_1:
                    num1Parties = 3;
                    break;
                case TeamLayoutEnum.PL_1_1_1_1:
                    num1Parties = 4;
                    break;
                case TeamLayoutEnum.PL_2:
                    num2Parties = 1;
                    break;
                case TeamLayoutEnum.PL_2_1:
                    num1Parties = 1;
                    num2Parties = 1;
                    break;
                case TeamLayoutEnum.PL_2_1_1:
                    num1Parties = 2;
                    num2Parties = 1;
                    break;
                case TeamLayoutEnum.PL_2_2:
                    num2Parties = 2;
                    break;
                case TeamLayoutEnum.PL_3:
                    num3Parties = 1;
                    break;
                case TeamLayoutEnum.PL_3_1:
                    num3Parties = 1;
                    num1Parties = 1;
                    break;
                case TeamLayoutEnum.PL_4:
                    num4Parties = 1;
                    break;
            }
            for (int i = 0; i < num1Parties; ++i)
            {
                AddParty(new Party(1));
            }
            for (int i = 0; i < num2Parties; ++i)
            {
                AddParty(new Party(2));
            }
            for (int i = 0; i < num3Parties; ++i)
            {
                AddParty(new Party(3));
            }
            for (int i = 0; i < num4Parties; ++i)
            {
                AddParty(new Party(4));
            }
        }

        public void AddParty(Party party)
        {
            mMembers.Add(party);
        }

        public int GetNumMembers()
        {
            int count = 0;
            foreach (Party party in mMembers)
            {
                count += party.Size;
            }
            return count;
        }

        public bool IsValid()
        {
            if (GetNumMembers() <= 4)
            {
                return true;
            }
            return false;
        }

        public Team CreateCopy()
        {
            Team team = new Team();
            foreach(Party party in mMembers)
            {
                team.mMembers.Add(party.CreateCopy());
            }
            return team;
        }

        public int TeamEffectiveness()
        {
            if (IsValid())
            {
                TeamLayoutEnum layout = GetLayout();
                return PartyScore.sPartyScore.PartyLayoutEffectiveness(layout);
            }
            return 0;
        }

        public TeamLayoutEnum GetLayout()
        {
            int num1Parties = 0;
            int num2Parties = 0;
            int num3Parties = 0;
            int num4Parties = 0;
            foreach (Party party in mMembers)
            {
                if (party.Size == 0)
                {
                    continue;
                }
                if (party.Size == 1)
                {
                    num1Parties += 1;
                }
                else if (party.Size == 2)
                {
                    num2Parties += 1;
                }
                else if (party.Size == 3)
                {
                    num3Parties += 1;
                }
                else if (party.Size == 4)
                {
                    num4Parties += 1;
                }
                else
                {
                    return TeamLayoutEnum.ERROR;
                }
            }

            if (num1Parties == 0)
            {
                if (num2Parties == 0)
                {
                    if(num3Parties == 0)
                    {
                        if(num4Parties == 0)
                        {
                            return TeamLayoutEnum.EMPTY;
                        }
                        else if( num4Parties == 1)
                        {
                            return TeamLayoutEnum.PL_4;
                        }
                    }
                    else if (num3Parties == 1)
                    {
                        return TeamLayoutEnum.PL_3;
                    }
                }
                else if (num2Parties == 1 && num3Parties == 0 && num4Parties == 0)
                {
                    return TeamLayoutEnum.PL_2;
                }
                else if (num2Parties == 2 && num3Parties == 0 && num4Parties == 0)
                {
                    return TeamLayoutEnum.PL_2_2;
                }
            }
            else if (num1Parties == 1)
            {
                if(num2Parties == 0)
                {
                    if(num3Parties == 0 && num4Parties == 0)
                    {
                        return TeamLayoutEnum.PL_1;
                    }
                    else if ( num3Parties == 1 && num4Parties == 0)
                    {
                        return TeamLayoutEnum.PL_3_1;
                    }
                }
                else if (num2Parties == 1 && num3Parties == 0 && num4Parties == 0)
                {
                    return TeamLayoutEnum.PL_2_1;
                }
            }
            else if (num1Parties == 2)
            {
                if (num2Parties == 0 && num3Parties == 0 && num4Parties == 0)
                {
                    return TeamLayoutEnum.PL_1_1;
                }
                else if (num2Parties == 1 && num3Parties == 0 && num4Parties == 0)
                {
                    return TeamLayoutEnum.PL_2_1_1;
                }
            }
            else if (num1Parties == 3)
            {
                if (num2Parties == 0 && num3Parties == 0 && num4Parties == 0)
                {
                    return TeamLayoutEnum.PL_1_1_1;
                }
            }
            else if (num1Parties == 4)
            {
                if (num2Parties == 0 && num3Parties == 0 && num4Parties == 0)
                {
                    return TeamLayoutEnum.PL_1_1_1_1;
                }
            }

            return TeamLayoutEnum.ERROR;
        }
    }
}
