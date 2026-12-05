using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Text;
using System.Windows.Forms;
using System.Xml;
using System.Xml.Serialization;
using System.IO;

namespace MatchScore
{
    public partial class Form1 : Form
    {
        string mFileName;
        List<SearchPass> mPassList = new List<SearchPass>();

        bool mbUpdateingUI = false;

        public Form1()
        {
            mFileName = null;

            InitializeComponent();

            Text = "Unnamed";
            UpdateDisplay(-1);
        }

        public void UpdateDisplay(int selectedPass)
        {
            mbUpdateingUI = true;
            VersionLable.Text = "Version:" + PartyScore.sPartyScore.Version.ToString();

            ScoreTeam0.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.EMPTY).ToString();
            ScoreTeam1.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1).ToString();
            ScoreTeam11.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1).ToString();
            ScoreTeam111.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1).ToString();
            ScoreTeam1111.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1_1).ToString();
            ScoreTeam2.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2).ToString();
            ScoreTeam21.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1).ToString();
            ScoreTeam211.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1_1).ToString();
            ScoreTeam22.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2_2).ToString();
            ScoreTeam3.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_3).ToString();
            ScoreTeam31.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_3_1).ToString();
            ScoreTeam4.Text = PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_4).ToString();

            TeamLayout.ListView.Items.Clear();

            for (TeamLayoutEnum survivor = TeamLayoutEnum.EMPTY; survivor <= TeamLayoutEnum.PL_4; ++survivor)
            {
                for (TeamLayoutEnum infected = TeamLayoutEnum.EMPTY; infected <= TeamLayoutEnum.PL_4; ++infected)
                {
                    string[] itemInfo = new string[8];
                    itemInfo[0] = "Survivor:" + survivor.ToString() + " Infected:" + infected.ToString();
                    for (int i = 1; i < 8; ++i)
                    {
                        itemInfo[i] = PartyScore.sPartyScore.GetScore(survivor,infected,i).ToString();
                    }
                    ListViewItem item = new ListViewItem(itemInfo);
                    TeamLayout.ListView.Items.Add(item);
                }
            }

            //update pass tab

            SearchPassList.Items.Clear();

            int index = 0;
            foreach (SearchPass pass in mPassList)
            {
                SearchPassList.Items.Add("SearchPass" + index.ToString());
                ++index;
            }

            if (selectedPass != -1 && selectedPass < mPassList.Count)
            {
                SearchPassList.SelectedIndex = selectedPass;
                SearchPass pass = mPassList[selectedPass];

                DifficultyPassCheck.Enabled = true;
                ExpPassCheck.Enabled = true;
                LanguagePassCheck.Enabled = true;
                MapPassCheck.Enabled = true;
                PartyScorePassCheck.Enabled = true;
                SkillPassCheck.Enabled = true;
                TeamSelectPassCheck.Enabled = true;
                VersionPassCheck.Enabled = true;

                SkillRangePassEdit.Enabled = true;
                ExpRangePassEdit.Enabled = true;             
   
                DifficultyPassCheck.Checked = pass.DifficultyCheck;
                ExpPassCheck.Checked = pass.ExpCheck;
                LanguagePassCheck.Checked = pass.LanguageCheck;
                MapPassCheck.Checked = pass.MapCheck;
                PartyScorePassCheck.Checked = pass.PartyCheck;
                SkillPassCheck.Checked = pass.SkillCheck;
                TeamSelectPassCheck.Checked = pass.TeamSelectCheck;
                VersionPassCheck.Checked = pass.VersionCheck;

                SkillRangePassEdit.Text = pass.SkillRange.ToString();
                ExpRangePassEdit.Text = pass.ExperienceRange.ToString();
            }
            else
            {
                SearchPassList.SelectedIndex = -1;

                DifficultyPassCheck.Enabled = false;
                ExpPassCheck.Enabled = false;
                LanguagePassCheck.Enabled = false;
                MapPassCheck.Enabled = false;
                PartyScorePassCheck.Enabled = false;
                SkillPassCheck.Enabled = false;
                TeamSelectPassCheck.Enabled = false;
                VersionPassCheck.Enabled = false;

                SkillRangePassEdit.Enabled = false;
                ExpRangePassEdit.Enabled = false;             
            }
            mbUpdateingUI = false;
        }

        private void ComputeScore_Click(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.ComputeScores();
            UpdateDisplay(SearchPassList.SelectedIndex);
        }

        private void loadToolStripMenuItem_Click(object sender, EventArgs e)
        {
            OpenFileDialog openFile = new OpenFileDialog(); ;
            openFile.Filter = "Match System Files (*.msf)|*.msf";
            openFile.FilterIndex = 1;
            openFile.RestoreDirectory = true;

            if(openFile.ShowDialog() == DialogResult.OK)
            {
                mFileName = openFile.FileName;
                Text = mFileName;
                LoadMss();
            }
        }

        void LoadMss()
        {
            mPassList.Clear();

            XmlReader reader = XmlReader.Create(mFileName);
            reader.ReadStartElement("MatchInfo");

            PartyScore.sPartyScore.Version = int.Parse(reader.ReadElementString("Version"));

            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.EMPTY, int.Parse(reader.ReadElementString("TeamEffectivenes0")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1, int.Parse(reader.ReadElementString("TeamEffectivenes1")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1, int.Parse(reader.ReadElementString("TeamEffectivenes11")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1, int.Parse(reader.ReadElementString("TeamEffectivenes111")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1_1, int.Parse(reader.ReadElementString("TeamEffectivenes1111")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2, int.Parse(reader.ReadElementString("TeamEffectivenes2")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1, int.Parse(reader.ReadElementString("TeamEffectivenes21")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1_1, int.Parse(reader.ReadElementString("TeamEffectivenes211")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2_2, int.Parse(reader.ReadElementString("TeamEffectivenes22")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_3, int.Parse(reader.ReadElementString("TeamEffectivenes3")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_3_1, int.Parse(reader.ReadElementString("TeamEffectivenes31")));
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_4, int.Parse(reader.ReadElementString("TeamEffectivenes4")));

            for (TeamLayoutEnum survivorTeam = TeamLayoutEnum.EMPTY; survivorTeam <= TeamLayoutEnum.PL_4; ++survivorTeam)
            {
                reader.ReadStartElement(survivorTeam.ToString());
                for (TeamLayoutEnum infectedTeam = TeamLayoutEnum.EMPTY; infectedTeam <= TeamLayoutEnum.PL_4; ++infectedTeam)
                {
                    reader.ReadStartElement(infectedTeam.ToString());
                    for (int i = 1; i < 8; ++i)
                    {
                        PartyScore.sPartyScore.SetScore(survivorTeam,infectedTeam,i,
                            int.Parse(reader.ReadElementString("PartySize" + i.ToString())));
                    }
                    reader.ReadEndElement();
                }
                reader.ReadEndElement();
            }

            try
            {
                reader.ReadStartElement("SearchPasses");
                int numPasses = int.Parse(reader.ReadElementString("NumPasses"));
                for (int pass = 0; pass < numPasses; ++pass)
                {
                    reader.ReadStartElement("SearchPass" + pass.ToString());

                    SearchPass passInfo = new SearchPass();
                    mPassList.Add(passInfo);

                    passInfo.DifficultyCheck = bool.Parse(reader.ReadElementString("DifficultyCheck"));
                    passInfo.ExpCheck = bool.Parse(reader.ReadElementString("ExpCheck"));
                    passInfo.ExperienceRange = int.Parse(reader.ReadElementString("ExperienceRange"));
                    passInfo.LanguageCheck = bool.Parse(reader.ReadElementString("LanguageCheck"));
                    passInfo.MapCheck = bool.Parse(reader.ReadElementString("MapCheck"));
                    passInfo.PartyCheck = bool.Parse(reader.ReadElementString("PartyCheck"));
                    passInfo.SkillCheck = bool.Parse(reader.ReadElementString("SkillCheck"));
                    passInfo.SkillRange = int.Parse(reader.ReadElementString("SkillRange"));
                    passInfo.TeamSelectCheck = bool.Parse(reader.ReadElementString("TeamSelectCheck"));
                    passInfo.VersionCheck = bool.Parse(reader.ReadElementString("VersionCheck"));

                    reader.ReadEndElement();
                }
                reader.ReadEndElement();
            }
            catch
            {
            }


            reader.ReadEndElement();
            reader.Close();

            UpdateDisplay(-1);
        }

        void SaveMss()
        {
            XmlWriter writer = XmlWriter.Create(mFileName);

            writer.WriteStartElement("MatchInfo");

            writer.WriteElementString("Version", PartyScore.sPartyScore.Version.ToString());
            writer.WriteElementString("TeamEffectivenes0", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.EMPTY).ToString());
            writer.WriteElementString("TeamEffectivenes1", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1).ToString());
            writer.WriteElementString("TeamEffectivenes11", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1).ToString());
            writer.WriteElementString("TeamEffectivenes111", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1).ToString());
            writer.WriteElementString("TeamEffectivenes1111", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1_1).ToString());
            writer.WriteElementString("TeamEffectivenes2", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2).ToString());
            writer.WriteElementString("TeamEffectivenes21", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1).ToString());
            writer.WriteElementString("TeamEffectivenes211", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1_1).ToString());
            writer.WriteElementString("TeamEffectivenes22", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_2_2).ToString());
            writer.WriteElementString("TeamEffectivenes3", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_3).ToString());
            writer.WriteElementString("TeamEffectivenes31", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_3_1).ToString());
            writer.WriteElementString("TeamEffectivenes4", PartyScore.sPartyScore.PartyLayoutEffectiveness(TeamLayoutEnum.PL_4).ToString());

            for (TeamLayoutEnum survivorTeam = TeamLayoutEnum.EMPTY; survivorTeam <= TeamLayoutEnum.PL_4; ++survivorTeam)
            {
                writer.WriteStartElement(survivorTeam.ToString());
                for (TeamLayoutEnum infectedTeam = TeamLayoutEnum.EMPTY; infectedTeam <= TeamLayoutEnum.PL_4; ++infectedTeam)
                {
                    writer.WriteStartElement(infectedTeam.ToString());
                    for (int i = 1; i < 8; ++i)
                    {
                        writer.WriteElementString("PartySize"+i.ToString(), PartyScore.sPartyScore.GetScore(survivorTeam, infectedTeam, i).ToString());
                    }
                    writer.WriteEndElement();
                }
                writer.WriteEndElement();
            }

            writer.WriteStartElement("SearchPasses");
            writer.WriteElementString("NumPasses", mPassList.Count.ToString());
            int index = 0;
            foreach (SearchPass pass in mPassList)
            {
                writer.WriteStartElement("SearchPass" + index.ToString());

                writer.WriteElementString("DifficultyCheck", pass.DifficultyCheck.ToString());
                writer.WriteElementString("ExpCheck", pass.ExpCheck.ToString());
                writer.WriteElementString("ExperienceRange", pass.ExperienceRange.ToString());
                writer.WriteElementString("LanguageCheck", pass.LanguageCheck.ToString());
                writer.WriteElementString("MapCheck", pass.MapCheck.ToString());
                writer.WriteElementString("PartyCheck", pass.PartyCheck.ToString());
                writer.WriteElementString("SkillCheck", pass.SkillCheck.ToString());
                writer.WriteElementString("SkillRange", pass.SkillRange.ToString());
                writer.WriteElementString("TeamSelectCheck", pass.TeamSelectCheck.ToString());
                writer.WriteElementString("VersionCheck", pass.VersionCheck.ToString());

                writer.WriteEndElement();
                ++index;
            }
            writer.WriteEndElement();

            writer.WriteEndElement();
            writer.Close();
        }

        void SaveAsMss()
        {
            SaveFileDialog saveFile = new SaveFileDialog();
            saveFile.Filter = "Match System Files (*.msf)|*.msf";
            saveFile.FilterIndex = 1;
            saveFile.RestoreDirectory = true;

            if(saveFile.ShowDialog() == DialogResult.OK)
            {
                mFileName = saveFile.FileName;
                Text = mFileName;
                SaveMss();
            }
        }

        private void saveToolStripMenuItem_Click(object sender, EventArgs e)
        {
            if (mFileName == null)
                SaveAsMss();
            else
                SaveMss();
        }

        private void saveAsToolStripMenuItem_Click(object sender, EventArgs e)
        {
            SaveAsMss();          
        } 
        
        private void exportToolStripMenuItem_Click(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.Version = PartyScore.sPartyScore.Version + 1;
            UpdateDisplay(SearchPassList.SelectedIndex);
            if (mFileName == null)
                SaveAsMss();
            else
                SaveMss();
            if (mFileName != null)
            {
                using (StreamWriter sw = new StreamWriter("MatchSystem.360.res"))
                {
                    sw.WriteLine("\"resource\\MatchSystem.360.res\"");
                    sw.WriteLine("{");
                    sw.WriteLine("   Version " + PartyScore.sPartyScore.Version.ToString());

                    for (TeamLayoutEnum survivorTeam = TeamLayoutEnum.EMPTY; survivorTeam <= TeamLayoutEnum.PL_4; ++survivorTeam)
                    {
                        sw.WriteLine("   " + survivorTeam.ToString());
                        sw.WriteLine("   {");
                        for (TeamLayoutEnum infectedTeam = TeamLayoutEnum.EMPTY; infectedTeam <= TeamLayoutEnum.PL_4; ++infectedTeam)
                        {
                            sw.WriteLine("      " + infectedTeam.ToString());
                            sw.WriteLine("      {");
                            for (int i = 1; i < 8; ++i)
                            {
                                sw.WriteLine("         PartySize" + i.ToString() + " " +
                                    PartyScore.sPartyScore.GetScore(survivorTeam, infectedTeam, i).ToString());
                            }
                            sw.WriteLine("      }");
                        }
                        sw.WriteLine("   }");
                    }

                    int index = 0;
                    foreach (SearchPass pass in mPassList)
                    {
                        sw.WriteLine("   SearchPass" + index.ToString());
                        sw.WriteLine("   {");

                        int temp = pass.DifficultyCheck ? 1 : 0; //this is kind of silly....
                        sw.WriteLine("      DifficultyCheck " + temp.ToString());

                        temp = pass.ExpCheck ? 1 : 0;
                        sw.WriteLine("      ExpCheck " + temp.ToString());

                        temp = pass.LanguageCheck ? 1 : 0;
                        sw.WriteLine("      LanguageCheck " + temp.ToString());

                        temp = pass.MapCheck ? 1 : 0;
                        sw.WriteLine("      MapCheck " + temp.ToString());

                        temp = pass.PartyCheck ? 1 : 0;
                        sw.WriteLine("      PartyCheck " + temp.ToString());

                        temp = pass.SkillCheck ? 1 : 0;
                        sw.WriteLine("      SkillCheck " + temp.ToString());

                        temp = pass.TeamSelectCheck ? 1 : 0;
                        sw.WriteLine("      TeamSelectCheck " + temp.ToString());

                        temp = pass.VersionCheck ? 1 : 0;
                        sw.WriteLine("      VersionCheck " + temp.ToString());

                        sw.WriteLine("      ExperienceRange " + pass.ExperienceRange.ToString());
                        sw.WriteLine("      SkillRange " + pass.SkillRange.ToString());

                        sw.WriteLine("   }");                       
                        ++index;
                    }

                    sw.WriteLine("}");
                }
            }
        }

        private void ScoreTeam0_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.EMPTY, int.Parse(ScoreTeam0.Text));
        }

        private void ScoreTeam1_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1, int.Parse(ScoreTeam1.Text));
        }

        private void ScoreTeam11_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1, int.Parse(ScoreTeam11.Text));
        }

        private void ScoreTeam2_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2, int.Parse(ScoreTeam2.Text));
        }

        private void ScoreTeam111_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1, int.Parse(ScoreTeam111.Text));
        }

        private void ScoreTeam21_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1, int.Parse(ScoreTeam21.Text));
        }

        private void ScoreTeam3_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_3, int.Parse(ScoreTeam3.Text));
        }

        private void ScoreTeam1111_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_1_1_1_1, int.Parse(ScoreTeam1111.Text));
        }

        private void ScoreTeam211_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2_1_1, int.Parse(ScoreTeam211.Text));
        }

        private void ScoreTeam22_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_2_2, int.Parse(ScoreTeam22.Text));
        }

        private void ScoreTeam31_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_3_1, int.Parse(ScoreTeam31.Text));
        }

        private void ScoreTeam4_TextChanged(object sender, EventArgs e)
        {
            PartyScore.sPartyScore.SetPartyLayoutEffectiveness(TeamLayoutEnum.PL_4, int.Parse(ScoreTeam4.Text));
        }

        private void NewSearchPass_Click(object sender, EventArgs e)
        {
            mPassList.Add(new SearchPass());
            UpdateDisplay(mPassList.Count-1);
        }

        private void DeleteSearchPass_Click(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && SearchPassList.SelectedIndex < mPassList.Count)
            {
                mPassList.RemoveRange(SearchPassList.SelectedIndex, 1);
                UpdateDisplay(SearchPassList.SelectedIndex);
            }
        }

        private void MoveUpSearchPass_Click(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && SearchPassList.SelectedIndex < mPassList.Count &&
                SearchPassList.SelectedIndex != 0)
            {
                SearchPass passSel = mPassList[SearchPassList.SelectedIndex];
                SearchPass passReplace = mPassList[SearchPassList.SelectedIndex-1];
                mPassList[SearchPassList.SelectedIndex-1] = passSel;
                mPassList[SearchPassList.SelectedIndex] = passReplace;
                UpdateDisplay(SearchPassList.SelectedIndex - 1);
            }
        }

        private void MoveDownSearchPass_Click(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && SearchPassList.SelectedIndex < mPassList.Count-1)
            {
                SearchPass passSel = mPassList[SearchPassList.SelectedIndex];
                SearchPass passReplace = mPassList[SearchPassList.SelectedIndex + 1];
                mPassList[SearchPassList.SelectedIndex + 1] = passSel;
                mPassList[SearchPassList.SelectedIndex] = passReplace;
                UpdateDisplay(SearchPassList.SelectedIndex + 1);
            }
        }

        private void SearchPassList_SelectedIndexChanged(object sender, EventArgs e)
        {
            if (mbUpdateingUI == false)
            {
                UpdateDisplay(SearchPassList.SelectedIndex);
            }
        }

        private void DifficultyPassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].DifficultyCheck = DifficultyPassCheck.Checked;
            }
        }

        private void ExpPassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].ExpCheck = ExpPassCheck.Checked;
            }
        }

        private void LanguagePassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].LanguageCheck = LanguagePassCheck.Checked;
            }
        }

        private void MapPassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].MapCheck = MapPassCheck.Checked;
            }
        }

        private void PartyScorePassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].PartyCheck = PartyScorePassCheck.Checked;
            }
        }

        private void SkillPassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].SkillCheck = SkillPassCheck.Checked;
            }
        }

        private void TeamSelectPassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].TeamSelectCheck = TeamSelectPassCheck.Checked;
            }
        }

        private void VersionPassCheck_CheckedChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].VersionCheck = VersionPassCheck.Checked;
            }
        }

        private void ExpRangePassEdit_TextChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].ExperienceRange = int.Parse(ExpRangePassEdit.Text);
            }           
        }

        private void SkillRangePassEdit_TextChanged(object sender, EventArgs e)
        {
            if (SearchPassList.SelectedIndex != -1 && !mbUpdateingUI)
            {
                mPassList[SearchPassList.SelectedIndex].SkillRange = int.Parse(SkillRangePassEdit.Text);
            }
        }
    }
}